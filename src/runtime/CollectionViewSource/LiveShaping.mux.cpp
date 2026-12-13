// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#if __has_include("Data.SortDescription.g.h")
#include "runtime/BindingExpression/BindingExpression.mux.h"
#include "Shaping.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    void ShapedView::observe(std::shared_ptr<Row> const& row, Rules const& rule)
    {
        decltype(row->watches) next;
        for (auto const& [path, mask] : rule.paths)
        {
            auto invalidate = [weak = get_weak(), target = std::weak_ptr<Row>(row), flags = mask]
            {
                auto self = weak.get();
                auto entry = target.lock();
                if (!self || !entry) return;
                self->tracking.check_thread();
                entry->dirty |= flags;
                self->schedule();
            };
            // Reconnect the suffix when an intermediate object or index changes.
            auto value = row->item.get();
            std::wstring_view remaining(path);
            while (value && !remaining.empty())
            {
                auto end = remaining.find_first_of(L".[");
                bool indexed = end == 0 && remaining.front() == L'[';
                if (indexed)
                {
                    end = remaining.find(L']');
                    if (end == remaining.npos) break;
                    ++end;
                }
                auto part = remaining.substr(0, end);
                if (part.empty()) break;
                auto watch = std::make_unique<Watch>(tracking);
                watch->target.set(value);
                if (auto owner = value.try_as<Xaml::DependencyObject>(); owner && !indexed)
                {
                    watch->property = mux::runtime::find_property(value, part);
                    if (watch->property)
                        watch->token.value = owner.RegisterPropertyChangedCallback(watch->property,
                            [invalidate](auto const&, auto const&) { invalidate(); });
                }
                if (!watch->token && indexed)
                    if (auto list = value.try_as<Items>())
                    {
                        watch->vector = true;
                        watch->token = list.VectorChanged([invalidate](auto const&, auto const&) { invalidate(); });
                    }
                if (!watch->token)
                    if (auto notify = value.try_as<Data::INotifyPropertyChanged>())
                        watch->token = notify.PropertyChanged([invalidate, name = hstring(part), indexed](
                            auto const&, Data::PropertyChangedEventArgs const& args)
                        {
                            auto member = args ? args.PropertyName() : hstring{};
                            if (member.empty() || member == name || (indexed && member == L"Item[]")) invalidate();
                        });
                if (watch->token) next.push_back(std::move(watch));
                remaining.remove_prefix(part.size());
                if (remaining.starts_with(L".")) remaining.remove_prefix(1);
                if (!remaining.empty()) value = BindingExpression::evaluate(value, part);
            }
        }
        row->watches.swap(next);
    }

    void ShapedView::schedule()
    {
        if (posted || deferred || restoring) return;
        auto queue = tracking.dispatcher();
        if (!queue) queue = UI::Dispatching::DispatcherQueue::GetForCurrentThread();
        if (queue)
        {
            posted = queue.TryEnqueue([weak = get_weak()]
            {
                if (auto self = weak.get())
                {
                    self->posted = false;
                    try { self->restore(); }
                    catch (hresult_error const& error)
                    {
                        self->stale = true;
                        OutputDebugStringW(error.message().c_str());
                    }
                }
            });
        }
        if (!posted && !busy) restore();
    }

    void ShapedView::restore()
    {
        if (busy || deferred || restoring || !active) return;
        if (pending || catchUp || stale) { drain(); return; }
        Flag restoreGuard(restoring);
        {
            Flag guard(busy);
            auto rule = rules();
            std::vector<std::pair<std::shared_ptr<Row>, unsigned>> dirty;
            for (auto const& row : rows)
                if (row->dirty) dirty.emplace_back(row, std::exchange(row->dirty, 0u));
            if (dirty.empty()) return;
            try
            {
                for (auto const& [row, flags] : dirty)
                {
                    observe(row, rule);
                    evaluate(row, rule, flags);
                }
                Ordered next;
                for (auto const& row : rows) if (row->accepted) next.push_back(row.get());
                stable_order(next, [&](Row* a, Row* b) { return rule.before(a, b); });
                sorted.swap(next);
                apply(sorted, rule, false, false);
            }
            catch (...) { stale = true; throw; }
        }
        drain();
    }
}
#endif
