// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#if __has_include("Data.SortDescription.g.h")
#include "runtime/Application/Application.mux.h"
#include "runtime/PropertyGroupDescription/PropertyGroupDescription.mux.h"
#include "Shaping.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    namespace
    {
        struct ShapeError : implements<ShapeError, Xaml::IUnhandledExceptionEventArgs>
        {
            explicit ShapeError(hresult_error const& error) : code(error.code()), message(error.message()) {}
            hstring GetRuntimeClassName() const { return hstring(name_of<Xaml::UnhandledExceptionEventArgs>()); }
            hresult Exception() const { return code; }
            hstring Message() const { return message; }
            bool Handled() const { return handled; }
            void Handled(bool value) { handled = value; }
            hresult code;
            hstring message;
            bool handled{};
        };

        void report(hresult_error const& error)
        {
            if (error.code() == RPC_E_WRONG_THREAD || error.code() == E_OUTOFMEMORY) throw error;
            if (auto app = Xaml::implementation::Application::Current())
            {
                auto args = make<ShapeError>(error).as<Xaml::UnhandledExceptionEventArgs>();
                get_self<Xaml::implementation::Application>(app)->m_UnhandledException(app, args);
                if (args.Handled()) return;
            }
            OutputDebugStringW(error.message().c_str());
        }
    }

    void ShapedView::recover(hresult_error const& error)
    {
        if (error.code() == RPC_E_WRONG_THREAD || error.code() == E_OUTOFMEMORY) throw error;
        stale = true;
        Failure failure;
        failure.attempt([&] { drain(); });
        report(error);
        try { failure.check(); }
        catch (hresult_error const& retry) { report(retry); }
    }

    Watch::~Watch()
    {
        if (!token) return;
        try
        {
            auto value = target.get();
            if (!value) return;
            if (property) value.as<Xaml::DependencyObject>().UnregisterPropertyChangedCallback(property, token.value);
            else if (vector) value.as<Items>().VectorChanged(token);
            else value.as<Data::INotifyPropertyChanged>().PropertyChanged(token);
        }
        catch (hresult_error const&) { /* The source apartment has closed. */ }
    }

    SortList ShapedView::SortDescriptions()
    {
        return ensure(sorts, [weak = get_weak()]
        {
            if (auto self = weak.get(); self && !self->settingSort)
            {
                if (self->sorts.get().Size()) self->custom.set(nullptr);
                self->request();
            }
        });
    }

    GroupList ShapedView::GroupDescriptions()
    {
        return ensure(descriptions, [weak = get_weak()]
        {
            if (auto self = weak.get())
            {
                decltype(descriptionWatches) next;
                std::vector<Data::GroupDescription> seen;
                for (auto const& description : snapshot(self->descriptions.get()))
                {
                    if (std::find(seen.begin(), seen.end(), description) != seen.end()) continue;
                    seen.push_back(description);
                    auto watch = std::make_unique<Watch>(self->tracking);
                    watch->target.set(description);
                    watch->token = description.PropertyChanged([weak](auto const&, auto const&)
                    {
                        if (auto owner = weak.get()) owner->request();
                    });
                    next.push_back(std::move(watch));
                }
                self->descriptionWatches.swap(next);
                self->request();
            }
        });
    }

    void ShapedView::CustomSort(Data::CollectionViewComparer const& value)
    {
        custom.set(value);
        if (auto list = sorts.get(); list && list.Size())
        {
            Flag guard(settingSort);
            list.Clear();
        }
        request();
    }

    wf::IClosable ShapedView::DeferRefresh()
    {
        tracking.check_thread();
        auto result = make<Deferral>(get_strong().as<Value>(), [weak = get_weak()]
        {
            if (auto self = weak.get(); self && !--self->deferred)
            {
                if (self->pending || self->catchUp || self->stale) self->drain();
                else self->restore();
            }
        });
        ++deferred;
        return result;
    }

    Request ShapedView::live(unsigned bit)
    {
        tracking.check_thread();
        return box_value((liveMask & bit) != 0).as<Request>();
    }

    void ShapedView::set_live(unsigned bit, Request const& value, hstring const& name)
    {
        tracking.check_thread();
        if (!value) throw hresult_invalid_argument();
        if (bool(liveMask & bit) == value.Value()) return;
        liveMask ^= bit;
        request(true);
        property(name);
    }

    Paths ShapedView::paths(Ref<Paths>& list, unsigned bit)
    {
        return ensure(list, [weak = get_weak(), bit]
        {
            if (auto self = weak.get(); self && (self->liveMask & bit)) self->request(true);
        });
    }

    bool ShapedView::writable() const
    {
        auto sort = sorts.get();
        auto group = descriptions.get();
        return (!active || observer.token) && !busy && !deferred && !stale && !grouped && !filter.get() && !custom.get() &&
            (!sort || !sort.Size()) && (!group || !group.Size());
    }

    bool Rules::before(Row const* a, Row const* b) const
    {
        int result = sort.compare(sort.custom ? a->item.get() : nullptr, a->keys,
            sort.custom ? b->item.get() : nullptr, b->keys);
        return result ? result < 0 : a->index < b->index;
    }

    Rules ShapedView::rules()
    {
        Rules result{ SortOrder(sorts.get(), custom.get(), culture), Filter(), snapshot(descriptions.get()), {} };
        auto explicitPaths = [&](Ref<Paths>& list, unsigned mask)
        {
            auto names = snapshot(list.get());
            for (auto const& name : names) if (!name.empty()) result.paths[name] |= mask;
            return !names.empty();
        };
        if ((liveMask & Sorting) && !explicitPaths(sortPaths, Sorting))
            for (auto const& field : result.sort.fields) if (!field.path.empty()) result.paths[field.path] |= Sorting;
        if (liveMask & Filtering) explicitPaths(filterPaths, Filtering);
        if ((liveMask & Grouping) && !explicitPaths(groupPaths, Grouping))
            for (auto const& description : result.groups)
                if (auto group = description.try_as<Data::PropertyGroupDescription>(); group && !group.PropertyName().empty())
                    result.paths[group.PropertyName()] |= Grouping;
        return result;
    }

    void ShapedView::request(bool liveOnly)
    {
        tracking.check_thread();
        if (liveOnly) catchUp = true;
        else pending = true;
        drain();
    }

    void ShapedView::drain()
    {
        if (busy || deferred) return;
        Flag guard(busy);
        Failure failure;
        for (unsigned pass = 0; (pending || catchUp || stale) && !deferred; ++pass)
        {
            if (pass == 8)
            {
                stale = true;
                throw hresult_illegal_method_call(L"A handler changed the view during every refresh.");
            }
            bool liveOnly = catchUp && !pending && !stale;
            pending = catchUp = stale = false;
            try { rebuild(liveOnly); }
            catch (...)
            {
                if (!failure.error) failure.error = std::current_exception();
                if (!pending && !catchUp) { stale = true; break; }
            }
        }
        failure.check();
    }

    void ShapedView::evaluate(std::shared_ptr<Row> const& row, Rules const& rule, unsigned kinds)
    {
        auto item = row->item.get();
        if (kinds & Filtering)
        {
            bool wasAccepted = row->accepted;
            row->accepted = !rule.filter || rule.filter(item);
            if (!wasAccepted && row->accepted) kinds = All;
        }
        if (!row->accepted) return;
        if (kinds & Sorting) row->keys = rule.sort.keys(item);
        if (kinds & Grouping)
        {
            row->names.clear();
            for (auto const& group : rule.groups)
            {
                auto name = group.GroupNameFromItem(item, int32_t(row->names.size()), rule.sort.culture);
                auto& names = row->names.emplace_back();
                if (name && (name.try_as<wc::IIterable<Value>>() || name.try_as<Interop::IBindableIterable>()))
                    for (auto const& key : mux::runtime::item_snapshot(name)) names.push_back(hold(tracking, key));
                else names.push_back(hold(tracking, name));
            }
        }
    }

    void ShapedView::rebuild(bool liveOnly)
    {
        auto rule = rules();
        if (!active && !rule.filter && !rule.sort.custom && rule.sort.fields.empty() && rule.groups.empty()) return;
        Rows next;
        Ordered accepted;
        auto items = mux::runtime::item_snapshot(SourceCollection());
        next.reserve(items.size());
        for (auto const& item : items)
        {
            auto row = std::make_shared<Row>(tracking, item, ++serial);
            row->index = uint32_t(next.size());
            observe(row, rule);
            next.push_back(std::move(row));
        }
        for (auto const& row : next)
        {
            evaluate(row, rule, All);
            if (row->accepted) accepted.push_back(row.get());
        }
        stable_order(accepted, [&](Row* a, Row* b) { return rule.before(a, b); });
        active = true;
        rows.swap(next);
        sorted.swap(accepted);
        apply(sorted, rule, true, liveOnly);
    }

    void ShapedView::source_changed(Change action, uint32_t index)
    {
        tracking.check_thread();
        if (!active && !busy && !stale) { View::source_changed(action, index); return; }

        // Do not throw a filter/comparer failure through the source's event
        // dispatcher. Its other subscribers must receive this change too.
        try
        {
            if (busy || deferred || stale) { request(); return; }
            if (action == Change::Reset) { request(); return; }
            auto source = SourceCollection();
            auto vector = source.try_as<Vector>();
            auto bindable = source.try_as<Interop::IBindableVector>();
            if (!vector && !bindable) { request(); return; }
            auto count = vector ? vector.Size() : bindable.Size();
            if (index > rows.size() || (action != Change::ItemInserted && index == rows.size()) ||
                count + (action == Change::ItemRemoved) != rows.size() + (action == Change::ItemInserted))
            {
                request();
                return;
            }
            {
                Flag guard(busy);
                auto rule = rules();
                auto old = action == Change::ItemInserted ? nullptr : rows[index];
                std::shared_ptr<Row> added;
                if (action != Change::ItemRemoved)
                {
                    added = std::make_shared<Row>(tracking, vector ? vector.GetAt(index) : bindable.GetAt(index),
                        old ? old->id : ++serial);
                    added->index = index;
                    observe(added, rule);
                    evaluate(added, rule, All);
                }
                if (old)
                {
                    std::erase(sorted, old.get());
                    rows.erase(rows.begin() + index);
                }
                if (added) rows.insert(rows.begin() + index, added);
                for (auto i = index; i < rows.size(); ++i) rows[i]->index = i;
                if (added && added->accepted)
                {
                    // Use an explicit binary search. A comparer supplied by
                    // the app is not guaranteed to be a strict weak order.
                    size_t lo{}, hi = sorted.size();
                    while (lo < hi)
                    {
                        auto mid = lo + (hi - lo) / 2;
                        if (rule.before(sorted[mid], added.get())) lo = mid + 1;
                        else hi = mid;
                    }
                    sorted.insert(sorted.begin() + lo, added.get());
                }
                if ((old && old->accepted) || (added && added->accepted))
                    apply(sorted, rule, false, false, old && added ? old->id : 0);
            }
            drain();
        }
        catch (hresult_error const& error) { recover(error); }
    }
}
#endif
