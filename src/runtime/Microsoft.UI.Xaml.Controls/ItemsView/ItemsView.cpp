// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsView/ItemsView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml/DataTemplate/DataTemplate.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace vectors = winrt::Windows::Foundation::Collections;
        using Object = mux::runtime::Object;
        using AP = Automation::AutomationProperties;

        // Native typed vectors need an object view. Forward individual edits so that
        // an insertion does not reset selection or recreate the entire visual tree.
        template<class T>
        Object adapt_items(Object const& source, std::shared_ptr<void>& subscription)
        {
            auto iterable = source.try_as<vectors::IIterable<T>>();
            if (!iterable) return nullptr;
            auto mirror = make_self<ItemCollection>().as<vectors::IVector<Object>>();
            auto copy = [](vectors::IVector<Object> const& target, vectors::IIterable<T> const& values)
            {
                std::vector<Object> snapshot;
                for (auto const& value : values) snapshot.push_back(box_value(value));
                target.ReplaceAll(snapshot);
            };
            copy(mirror, iterable);
            if (auto observable = source.try_as<vectors::IObservableVector<T>>())
            {
                auto token = observable.VectorChanged(auto_revoke, [weak = make_weak(mirror), copy](
                    vectors::IObservableVector<T> const& sender, vectors::IVectorChangedEventArgs const& args)
                {
                    auto target = weak.get();
                    if (!target) return;
                    auto items = sender.template as<vectors::IVector<T>>();
                    auto index = args.Index();
                    using Change = vectors::CollectionChange;
                    switch (args.CollectionChange())
                    {
                    case Change::ItemInserted: target.InsertAt(index, box_value(items.GetAt(index))); break;
                    case Change::ItemChanged: target.SetAt(index, box_value(items.GetAt(index))); break;
                    case Change::ItemRemoved: target.RemoveAt(index); break;
                    default: copy(target, items); break;
                    }
                });
                subscription = std::make_shared<decltype(token)>(std::move(token));
            }
            return mirror;
        }

        Object source_for_view(Object const& value, std::shared_ptr<void>& subscription)
        {
            if (!value || value.try_as<Controls::ItemsSourceView>() || value.try_as<vectors::IIterable<Object>>() ||
                value.try_as<Interop::IBindableIterable>()) return value;
            if (auto adapted = adapt_items<Controls::SelectorBarItem>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<Controls::ItemContainer>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<hstring>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<int32_t>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<double>(value, subscription)) return adapted;
            return value;
        }
    }

    ItemsView::ItemsView()
    {
        Model selected, focused;
        selection.set(selected);
        current.set(focused);
        selected.SingleSelect(true);
        focused.SingleSelect(true);
        selected.SelectionChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->selection_changed();
        });
        focused.SelectionChanged([weak = get_weak()](Model const& sender, auto const&)
        {
            if (auto view = weak.get())
            {
                auto index = sender.SelectedIndex();
                view->update(CurrentItemIndexDescriptor, Source::Local, box_value(index ? index.GetAt(0) : -1));
            }
        });
    }

    ItemsView::~ItemsView()
    {
        try
        {
            if (rendering) Media::CompositionTarget::Rendering(rendering);
            collection.revoke();
            subscriptions.clear();
            if (saved)
                if (auto scroll = ScrollView())
                {
                    if (auto presenter = scroll.ScrollPresenter()) presenter.VerticalScrollController(savedController.get());
                    scroll.VerticalScrollBarVisibility(savedVisibility);
                }
        }
        catch (...) { /* The presenter may already be disconnected during teardown. */ }
    }

    ItemsView::Subscription::~Subscription()
    {
        try
        {
            if (auto container = item.get(); container && selected)
                container.UnregisterPropertyChangedCallback(Item::IsSelectedProperty(), selected);
        }
        catch (...) { /* A recycled element can be disconnected before its owner. */ }
    }

    ItemsView::Visual ItemsView::default_content()
    {
        update(IsTabStopDescriptor, Source::Style, box_value(false));
        update(TabNavigationDescriptor, Source::Style, box_value(Input::KeyboardNavigationMode::Once));
        update(TabFocusNavigationDescriptor, Source::Style, box_value(Input::KeyboardNavigationMode::Once));
        update(XYFocusKeyboardNavigationDescriptor, Source::Style, box_value(Input::XYFocusKeyboardNavigationMode::Disabled));
        if (!Layout()) update(LayoutDescriptor, Source::Style, Controls::StackLayout{});
        Repeater part;
        part.Name(L"PART_ItemsRepeater");
        part.HorizontalCacheLength(0);
        part.VerticalAlignment(Xaml::VerticalAlignment::Top);
        part.XYFocusKeyboardNavigation(XYFocusKeyboardNavigation());

        Scroll scroll;
        scroll.Name(L"PART_ScrollView");
        get_self<Xaml::implementation::FrameworkElement>(scroll.as<Element>())->scopeRoot = true;
        scroll.HorizontalAnchorRatio(NAN);
        scroll.TabNavigation(TabNavigation());
        scroll.XYFocusKeyboardNavigation(XYFocusKeyboardNavigation());
        scroll.Content(part);
        template_binding(scroll, Controls::Control::BackgroundProperty(), BackgroundProperty());
        template_binding(scroll, Controls::Control::BorderBrushProperty(), BorderBrushProperty());
        template_binding(scroll, Controls::Control::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(scroll, Controls::Control::CornerRadiusProperty(), CornerRadiusProperty());
        return scroll;
    }

    void ItemsView::detach()
    {
        keys.clear();
        finish_bring();
        completed.revoke();
        bringing.revoke();
        anchor.revoke();
        prepared.revoke();
        shifted.revoke();
        clearing.revoke();
        if (auto part = repeater())
        {
            for (auto const& child : node(part).children()) clear_item(child);
            part.ClearValue(Repeater::ItemsSourceProperty());
            part.ClearValue(Repeater::ItemTemplateProperty());
            part.ClearValue(Repeater::LayoutProperty());
        }
        subscriptions.clear();
        items = nullptr;
        if (auto scroll = ScrollView(); scroll && saved)
        {
            if (auto presenter = scroll.ScrollPresenter()) presenter.VerticalScrollController(savedController.get());
            scroll.VerticalScrollBarVisibility(savedVisibility);
        }
        // A controller change can synchronously call apply_controller again.
        // Clear the old part before dropping its inherited controller.
        saved = false;
        savedController.set(nullptr);
        update(ScrollViewDescriptor, Source::Local, Object{ nullptr });
        update(VerticalScrollControllerDescriptor, Source::Inherited, std::nullopt);
    }

    void ItemsView::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"OnApplyTemplate");
        if (repeater() || ScrollView()) detach();
        Control::OnApplyTemplate();
        auto scroll = GetTemplateChild(L"PART_ScrollView").try_as<Scroll>();
        if (scroll)
        {
            scroll.ApplyTemplate();
            update(ScrollViewDescriptor, Source::Local, scroll);
            anchor = scroll.AnchorRequested(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto view = weak.get())
                    if (auto target = view->bringTarget.get(); target && target.Visibility() == Xaml::Visibility::Visible)
                        if (auto part = view->repeater(); part && part.GetElementIndex(target) >= 0)
                            args.AnchorElement(target);
            });
            bringing = scroll.BringingIntoView(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto view = weak.get(); view && view->scrolling && args.RequestEventArgs() &&
                    args.RequestEventArgs().TargetElement() == view->bringTarget.get())
                    view->scrollId = args.CorrelationId();
            });
            completed = scroll.ScrollCompleted(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto view = weak.get(); view && view->scrolling && args.CorrelationId() == view->scrollId)
                {
                    view->retain_anchor();
                }
            });
            apply_controller();
        }
        auto part = GetTemplateChild(L"PART_ItemsRepeater").try_as<Repeater>();
        if (!part && scroll)
            if (auto content = scroll.Content().try_as<Repeater>(); content && content.Name() == L"PART_ItemsRepeater") part = content;
        if (!part) return;
        items = part;
        prepared = part.ElementPrepared(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->prepare_item(args.Element(), args.Index());
        });
        clearing = part.ElementClearing(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->clear_item(args.Element());
        });
        shifted = part.ElementIndexChanged(auto_revoke, [](auto const&, auto const& args)
        {
            AP::SetPositionInSet(args.Element(), args.NewIndex() + 1);
        });
        if (Layout()) part.Layout(Layout());
        part.Margin(Padding());
        part.ItemTransitionProvider(ItemTransitionProvider());
        bind_source();
        for (auto const& child : node(part).children()) prepare_item(child, part.GetElementIndex(child));
    }

    void ItemsView::apply_controller()
    {
        auto scroll = ScrollView();
        if (!scroll) return;
        auto presenter = scroll.ScrollPresenter();
        if (!presenter) return;
        if (!saved)
        {
            savedController.set(presenter.VerticalScrollController());
            savedVisibility = scroll.VerticalScrollBarVisibility();
            saved = true;
            update(VerticalScrollControllerDescriptor, Source::Inherited, savedController.get());
        }
        auto controller = VerticalScrollController();
        scroll.VerticalScrollBarVisibility(controller == savedController.get() ? savedVisibility :
            Controls::ScrollingScrollBarVisibility::Hidden);
        presenter.VerticalScrollController(controller);
    }

    void ItemsView::changing_root(bool entering)
    {
        Control::changing_root(entering);
        if (entering) apply_controller();
        else
        {
            keys.clear();
            finish_bring();
            update_reference(true);
        }
    }

    ItemsView::Size ItemsView::ArrangeOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"ArrangeOverride", true);
        auto result = Control::ArrangeOverride(size);
        if (!saved) apply_controller();
        update_reference();
        return result;
    }

    void ItemsView::set_source()
    {
        collection.revoke();
        sourceSubscription.reset();
        pendingSelection = false;
        auto data = source_for_view(ItemsSource(), sourceSubscription);
        auto view = data.try_as<Controls::ItemsSourceView>();
        if (data && !view) view = Controls::ItemsSourceView(data);
        sourceView.set(view);
        if (auto part = repeater()) part.ItemsSource(view);
        // Use the same snapshot for both models. Subscribe the view last so
        // shifted indices are in place before synchronizing realized containers.
        model().Source(view);
        current.get().Source(view);
        bind_source();
    }

    void ItemsView::bind_source()
    {
        collection.revoke();
        auto view = sourceView.get();
        if (auto part = repeater())
        {
            part.ItemsSource(view);
            ensure_template();
        }
        if (view)
            collection = view.CollectionChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->source_changed();
            });
    }

    void ItemsView::ensure_template()
    {
        auto part = repeater();
        if (!part || changingTemplate) return;
        auto factory = ItemTemplate();
        auto implicit = implicitTemplate.get();
        if (!factory || factory == implicit)
        {
            auto view = sourceView.get();
            if (view && view.Count() && !view.GetAt(0).try_as<Visual>())
            {
                if (!implicit)
                {
                    Xaml::DataTemplate blueprint;
                    get_self<Xaml::implementation::DataTemplate>(blueprint)->build = []() -> Visual
                    {
                        Item container;
                        Controls::TextBlock text;
                        container.Child(text);
                        container.RegisterPropertyChangedCallback(Xaml::FrameworkElement::DataContextProperty(),
                            [weak = make_weak(text)](Xaml::DependencyObject const& sender, auto const&)
                        {
                            if (auto label = weak.get()) label.Text(mux::runtime::item_text(sender.as<Item>().DataContext()));
                        });
                        return container;
                    };
                    implicit = blueprint.as<Xaml::IElementFactory>();
                    implicitTemplate.set(implicit);
                }
                factory = implicit;
            }
            else factory = nullptr;
            if (factory != ItemTemplate())
            {
                changingTemplate = true;
                try { ItemTemplate(factory); }
                catch (...) { changingTemplate = false; throw; }
                changingTemplate = false;
            }
        }
        part.ItemTemplate(ItemTemplate());
    }

    void ItemsView::source_changed()
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"OnItemsSourceChanged");
        if (pendingSelection) sync_selection();
        ensure_template();
        referenceIndex = -1;
        if (auto part = repeater())
            for (auto const& child : node(part).children()) AP::SetSizeOfSet(child, count());
    }

    int32_t ItemsView::count()
    {
        auto view = sourceView.get();
        return view ? view.Count() : 0;
    }

    void ItemsView::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"OnPropertyChanged", true, key.name);
        if (&key == &TemplateDescriptor) detach();
        Control::replaced(key, old, next);
        if (&key == &ItemsSourceDescriptor) set_source();
        else if (&key == &ItemTemplateDescriptor) ensure_template();
        else if (&key == &VerticalScrollControllerDescriptor) apply_controller();
        else if (&key == &SelectionModeDescriptor || &key == &IsItemInvokedEnabledDescriptor)
        {
            if (&key == &SelectionModeDescriptor)
            {
                model().SingleSelect(SelectionMode() == Mode::Single);
                if (SelectionMode() == Mode::None) DeselectAll();
            }
            if (auto part = repeater())
                for (auto const& child : node(part).children())
                    if (auto item = child.try_as<Item>()) configure(item);
        }
        else if (auto part = repeater())
        {
            if (&key == &LayoutDescriptor) part.Layout(Layout());
            if (&key == &PaddingDescriptor) part.Margin(Padding());
            if (&key == &ItemTransitionProviderDescriptor) part.ItemTransitionProvider(ItemTransitionProvider());
        }
    }
}
