// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "CollectionViewSource.mux.h"
#include "CollectionView.h"
#if __has_include("Data.SortDescription.g.h")
#include "runtime/FilterEventArgs/FilterEventArgs.mux.h"
#include "Shaping.h"
#endif

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    using namespace views;

    void CollectionViewSource::replacing(Property const& key, Object const&, Object const& value)
    {
        if (&key == &SourceDescriptor && value)
        {
            if (value.try_as<Data::ICollectionView>() || (!value.try_as<Data::ICollectionViewFactory>() &&
                !value.try_as<wc::IIterable<Value>>() && !value.try_as<Interop::IBindableIterable>()))
                throw hresult_invalid_argument(L"CollectionViewSource requires a collection or a view factory.");
        }
    }

#if __has_include("Data.SortDescription.g.h")
    void CollectionViewSource::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key != &CultureDescriptor) return;
        try { validate_culture(unbox_value<hstring>(next)); }
        catch (hresult_invalid_argument const&)
        {
            // Binding and SetValue bypass the projected setter. Restore the
            // old effective DP without removing the binding. A callback may
            // supply a valid replacement, read by changed() after the restore.
            Flag guard(restoringCulture);
            update(key, Xaml::implementation::DependencyObject::Source::Local, old);
        }
    }
#endif

    void CollectionViewSource::changed(Property const& key)
    {
        if (&key == &SourceDescriptor || &key == &IsSourceGroupedDescriptor || &key == &ItemsPathDescriptor) rebuild();
#if __has_include("Data.SortDescription.g.h")
        else if ((&key == &CultureDescriptor && !restoringCulture) || &key == &IsLiveSortingRequestedDescriptor ||
            &key == &IsLiveFilteringRequestedDescriptor || &key == &IsLiveGroupingRequestedDescriptor) rules_changed();
#endif
    }

    void CollectionViewSource::rebuild()
    {
        auto epoch = ++generation;
        bool shape{};
#if __has_include("Data.SortDescription.g.h")
        if (deferred) { pendingView = true; return; }
        pendingView = false;
        pendingRules = false;
        shape = requested();
        forwarded.set(nullptr);
        forwardedCulture.clear();
#endif
        auto source = Source();
        Data::ICollectionView view{ nullptr };
        if (source)
        {
            auto factory = source.try_as<Data::ICollectionViewFactory>();
            auto path = ItemsPath();
            if (factory) view = factory.CreateView();
            else
            {
                if (shape && IsSourceGrouped()) throw hresult_illegal_method_call(L"A pre-grouped source cannot be shaped.");
#if __has_include("Data.SortDescription.g.h")
                if (!IsSourceGrouped() && (shape || source.try_as<Vector>() || source.try_as<Interop::IBindableVector>()))
                {
                    auto value = make_self<ShapedView>();
                    value->initialize(source, false, {});
                    view = value.as<Data::ICollectionView>();
                }
                else
#endif
                {
                    auto value = make_self<views::View>();
                    value->initialize(source, IsSourceGrouped(), path ? path.Path() : hstring{});
                    view = value.as<Data::ICollectionView>();
                }
            }
            if (generation != epoch) return;
            if (!view) throw hresult_error(E_UNEXPECTED);
#if __has_include("Data.SortDescription.g.h")
            pendingRules = true;
            flush(view, epoch);
            if (generation != epoch) return;
#endif
            view.MoveCurrentToFirst();
            if (generation != epoch) return;
        }
        update(ViewDescriptor, Xaml::implementation::DependencyObject::Source::Local, view);
    }

#if __has_include("Data.SortDescription.g.h")
    SortList CollectionViewSource::SortDescriptions()
    {
        return ensure(sorts, [weak = get_weak()]
        {
            if (auto self = weak.get(); self && !self->settingSort)
            {
                if (self->sorts.get().Size()) self->custom.set(nullptr);
                self->rules_changed();
            }
        });
    }

    GroupList CollectionViewSource::GroupDescriptions()
    {
        return ensure(groups, [weak = get_weak()] { if (auto self = weak.get()) self->rules_changed(); });
    }

    Paths CollectionViewSource::LiveSortingProperties()
    {
        return ensure(sortPaths, [weak = get_weak()] { if (auto self = weak.get()) self->rules_changed(); });
    }

    Paths CollectionViewSource::LiveFilteringProperties()
    {
        return ensure(filterPaths, [weak = get_weak()] { if (auto self = weak.get()) self->rules_changed(); });
    }

    Paths CollectionViewSource::LiveGroupingProperties()
    {
        return ensure(groupPaths, [weak = get_weak()] { if (auto self = weak.get()) self->rules_changed(); });
    }

    void CollectionViewSource::CustomSort(Data::CollectionViewComparer const& value)
    {
        auto list = sorts.get();
        bool clear = value && list && list.Size();
        if (value == CustomSort() && !clear) return;
        custom.set(value);
        if (clear)
        {
            Flag guard(settingSort);
            list.Clear();
        }
        rules_changed();
    }

    event_token CollectionViewSource::Filter(Data::FilterEventHandler const& handler)
    {
        auto token = AddEvent(filterEvent, handler);
        filterChanged = true;
        try { rules_changed(); }
        catch (...)
        {
            RemoveEvent(filterEvent, token);
            filterChanged = pendingRules = true;
            throw;
        }
        return token;
    }

    void CollectionViewSource::Filter(event_token const& token) noexcept
    {
        RemoveEvent(filterEvent, token);
        filterChanged = true;
        try { rules_changed(); }
        catch (...) { pendingRules = true; }
    }

    bool CollectionViewSource::requested() const
    {
        auto sort = sorts.get();
        auto group = groups.get();
        return (sort && sort.Size()) || (group && group.Size()) || custom.get() || has_handler(filterEvent);
    }

    void CollectionViewSource::rules_changed()
    {
        pendingRules = true;
        if (deferred || copying || !Source()) return;
        auto view = View();
        if (!view || (requested() && !view.try_as<Shape>() && !IsSourceGrouped() &&
            !Source().try_as<Data::ICollectionViewFactory>())) rebuild();
        else flush(view, generation);
    }

    void CollectionViewSource::flush(Data::ICollectionView const& view, uint64_t epoch)
    {
        Flag guard(copying);
        auto shape = view.try_as<Shape>();
        if (!shape)
        {
            if (requested()) throw hresult_illegal_method_call(L"The view does not support shaping.");
            pendingRules = false;
            return;
        }
        for (unsigned pass = 0; pendingRules && generation == epoch && !deferred; ++pass)
        {
            if (pass == 8) throw hresult_illegal_method_call(L"CollectionViewSource rules changed on every copy.");
            pendingRules = false;
            try { copy(shape, epoch); }
            catch (...)
            {
                if (generation == epoch) pendingRules = true;
                throw;
            }
        }
    }

    void CollectionViewSource::copy(Shape const& shape, uint64_t epoch)
    {
        // Freeze the inputs before the first call out to a factory view.
        auto sort = snapshot(sorts.get());
        auto group = snapshot(groups.get());
        auto compare = custom.get();
        auto locale = Culture();
        bool handled = has_handler(filterEvent);
        bool replaceFilter = std::exchange(filterChanged, false);
        auto sortNames = snapshot(sortPaths.get());
        auto filterNames = snapshot(filterPaths.get());
        auto groupNames = snapshot(groupPaths.get());
        auto unchanged = [&] { return generation == epoch; };
        wf::IClosable batch{ nullptr };
        auto writing = [&]
        {
            if (!unchanged()) return false;
            if (!batch) batch = shape.DeferRefresh();
            if (!batch) throw hresult_error(E_UNEXPECTED);
            return unchanged();
        };
        auto sync = [&]<class T>(List<T> const& target, std::vector<T> const& values)
        {
            if (!target) throw hresult_error(E_UNEXPECTED);
            if (snapshot(target) == values || !writing()) return;
            if (target.Size()) target.Clear();
            for (auto const& value : values)
            {
                if (!unchanged()) return;
                target.Append(value);
            }
        };
        Failure failure;
        failure.attempt([&]
        {
            auto previous = shape.Culture();
            if (locale != previous && (!locale.empty() || previous == forwardedCulture) && writing()) shape.Culture(locale);
            if (!unchanged()) return;
            forwardedCulture = locale;
            if (shape.CanSort())
            {
                sync(shape.SortDescriptions(), sort);
                if (!unchanged()) return;
                auto prior = shape.CustomSort();
                if (compare != prior && (compare || prior == forwarded.get()) && writing()) shape.CustomSort(compare);
                if (!unchanged()) return;
                forwarded.set(compare);
            }
            else if (compare || !sort.empty()) throw hresult_illegal_method_call(L"The view cannot sort.");
            if (!unchanged()) return;
            if (shape.CanFilter())
            {
                if (handled && !wrapper.get())
                    wrapper.set([weak = get_weak()](Value const& item)
                    {
                        auto self = weak.get();
                        if (!self || !self->has_handler(filterEvent)) return true;
                        auto args = make<implementation::FilterEventArgs>(item);
                        self->raise<Data::FilterEventHandler>(filterEvent, self.as<Data::CollectionViewSource>(), args);
                        return args.Accepted();
                    });
                Data::CollectionViewFilter predicate = handled ? wrapper.get() : nullptr;
                if (((handled && replaceFilter) || shape.Filter() != predicate) && writing()) shape.Filter(predicate);
            }
            else if (handled) throw hresult_illegal_method_call(L"The view cannot filter.");
            if (!unchanged()) return;
            if (shape.CanGroup()) sync(shape.GroupDescriptions(), group);
            else if (!group.empty()) throw hresult_illegal_method_call(L"The view cannot group.");
            if (!unchanged()) return;
            if (auto live = shape.try_as<Live>())
            {
                auto differs = [](Request const& old, bool value) { return !old || old.Value() != value; };
                if (live.CanChangeLiveSorting())
                {
                    sync(live.LiveSortingProperties(), sortNames);
                    if (differs(live.IsLiveSorting(), IsLiveSortingRequested()) && writing()) live.IsLiveSorting(IsLiveSortingRequested());
                }
                if (unchanged() && live.CanChangeLiveFiltering())
                {
                    sync(live.LiveFilteringProperties(), filterNames);
                    if (differs(live.IsLiveFiltering(), IsLiveFilteringRequested()) && writing()) live.IsLiveFiltering(IsLiveFilteringRequested());
                }
                if (unchanged() && live.CanChangeLiveGrouping())
                {
                    sync(live.LiveGroupingProperties(), groupNames);
                    if (differs(live.IsLiveGrouping(), IsLiveGroupingRequested()) && writing()) live.IsLiveGrouping(IsLiveGroupingRequested());
                }
            }
        });
        if (batch) failure.attempt([&] { batch.Close(); });
        failure.check();
    }

    void CollectionViewSource::Refresh()
    {
        if (pendingRules && !deferred && !copying) rules_changed();
        else if (!pendingView)
            if (auto shape = View().try_as<Shape>()) shape.Refresh();
    }

    wf::IClosable CollectionViewSource::DeferRefresh()
    {
        tracking.check_thread();
        auto result = make<Deferral>(get_strong().as<Object>(), [weak = get_weak()]
        {
            if (auto self = weak.get()) self->end_defer();
        });
        for (unsigned pass = 0; !deferred && !deferral.get(); ++pass)
        {
            auto epoch = generation;
            auto shape = View().try_as<Shape>();
            if (!shape) break;
            if (pass == 8) throw hresult_illegal_method_call();
            auto batch = shape.DeferRefresh();
            if (!batch) throw hresult_error(E_UNEXPECTED);
            if (epoch == generation && !deferred && !deferral.get()) deferral.set(batch);
            else batch.Close();
        }
        ++deferred;
        return result;
    }

    void CollectionViewSource::end_defer()
    {
        if (--deferred) return;
        auto batch = deferral.get();
        deferral.set(nullptr);
        Failure failure;
        failure.attempt([&]
        {
            if (pendingView) rebuild();
            else if (pendingRules) rules_changed();
        });
        if (batch) failure.attempt([&] { batch.Close(); });
        failure.check();
    }
#endif
}
