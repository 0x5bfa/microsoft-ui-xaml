// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SelectorBar/SelectorBar.h"
#include "xaml/Microsoft.UI.Private.Controls/SelectorBarTestHooks/SelectorBarTestHooks.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml/Collections/CollectionEvent.h"
#include "Controls.SelectorBarSelectionChangedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace vectors = winrt::Windows::Foundation::Collections;
        using BarItem = Controls::SelectorBarItem;
        using BarList = vectors::IVector<BarItem>;
        using Observable = vectors::IObservableVector<BarItem>;

        struct BarItems;
        using Storage = mux::runtime::TrackedVector<BarItems, BarItem, winrt::implements<BarItems,
            BarList, vectors::IIterable<BarItem>, Observable, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>;

        struct BarItems : Storage
        {
            using Handler = vectors::VectorChangedEventHandler<BarItem>;
            using Change = vectors::CollectionChange;
            event_token VectorChanged(Handler const& handler) { return events.add(handler); }
            void VectorChanged(event_token const& token) noexcept { events.remove(token); }
            void SetAt(uint32_t index, BarItem const& item)
            {
                Storage::SetAt(index, item);
                notify(Change::ItemChanged, index);
            }
            void InsertAt(uint32_t index, BarItem const& item)
            {
                Storage::InsertAt(index, item);
                notify(Change::ItemInserted, index);
            }
            void Append(BarItem const& item) { InsertAt(Size(), item); }
            void RemoveAt(uint32_t index)
            {
                Storage::RemoveAt(index);
                notify(Change::ItemRemoved, index);
            }
            void RemoveAtEnd() { RemoveAt(Size() - 1); }
            void Clear() { Storage::Clear(); notify(Change::Reset, 0); }
            void ReplaceAll(array_view<BarItem const> values) { Storage::ReplaceAll(values); notify(Change::Reset, 0); }

        private:
            mux::runtime::CollectionEvent<Handler> events{ tracking };
            void notify(Change change, uint32_t index)
            {
                events.notify(get_strong().as<Observable>(), make<mux::runtime::VectorChangeArgs>(change, index));
            }
        };

        bool focusable(BarItem const& item)
        {
            return item && item.Visibility() == Xaml::Visibility::Visible && item.IsTabStop() &&
                (item.IsEnabled() || item.AllowFocusWhenDisabled());
        }

        void orient(Controls::ItemsView const& part)
        {
            if (auto scroll = part.ScrollView()) scroll.ContentOrientation(Controls::ScrollingContentOrientation::Horizontal);
        }
    }

    SelectorBar::SelectorBar()
    {
        initialize(ItemsDescriptor, make_self<BarItems>().as<BarList>());
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get(); owner && !owner->SelectedItem()) owner->sync_from_view();
        });
    }

    SelectorBar::~SelectorBar()
    {
        try { detach(); }
        catch (...) { /* The template may be disconnected during shutdown. */ }
    }

    SelectorBar::Visual SelectorBar::default_content()
    {
        update(HorizontalAlignmentDescriptor, Source::Style, box_value(Xaml::HorizontalAlignment::Left));
        update(VerticalAlignmentDescriptor, Source::Style, box_value(Xaml::VerticalAlignment::Top));
        update(IsTabStopDescriptor, Source::Style, box_value(false));
        update(TabNavigationDescriptor, Source::Style, box_value(Input::KeyboardNavigationMode::Once));
        update(TabFocusNavigationDescriptor, Source::Style, box_value(Input::KeyboardNavigationMode::Once));
        update(PaddingDescriptor, Source::Style, box_value(Xaml::Thickness{ 0, 4, 0, 4 }));

        Controls::Grid frame;
        get_self<Xaml::implementation::FrameworkElement>(frame.as<Element>())->scopeRoot = true;
        template_binding(frame, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        template_binding(frame, Controls::Grid::BorderBrushProperty(), BorderBrushProperty());
        template_binding(frame, Controls::Grid::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(frame, Controls::Grid::CornerRadiusProperty(), CornerRadiusProperty());

        View part;
        part.Name(L"PART_ItemsView");
        Controls::StackLayout layout;
        layout.Orientation(Controls::Orientation::Horizontal);
        part.Layout(layout);
        template_binding(part, View::ItemsSourceProperty(), ItemsProperty());
        template_binding(part, Controls::Control::TabNavigationProperty(), TabNavigationProperty());
        template_binding(part, Controls::Control::PaddingProperty(), PaddingProperty());
        template_binding(part, Xaml::FrameworkElement::MaxWidthProperty(), MaxWidthProperty());
        template_binding(part, Xaml::FrameworkElement::MaxHeightProperty(), MaxHeightProperty());
        frame.Children().Append(part);
        return frame;
    }

    void SelectorBar::detach()
    {
        if (auto part = view.get())
        {
            if (selectionToken) part.UnregisterPropertyChangedCallback(View::SelectedItemProperty(), std::exchange(selectionToken, 0));
            if (scrollToken) part.UnregisterPropertyChangedCallback(View::ScrollViewProperty(), std::exchange(scrollToken, 0));
            // Release the old repeater's children before a new template adopts them.
            part.ItemsSource(nullptr);
        }
        view = nullptr;
    }

    void SelectorBar::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"SelectorBar", L"OnApplyTemplate");
        detach();
        Control::OnApplyTemplate();
        auto part = GetTemplateChild(L"PART_ItemsView").try_as<View>();
        if (part)
        {
            view = part;
            if (part.ItemsSource() != Items()) part.ItemsSource(Items());
            selectionToken = part.RegisterPropertyChangedCallback(View::SelectedItemProperty(),
                [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->sync_from_view();
            });
            scrollToken = part.RegisterPropertyChangedCallback(View::ScrollViewProperty(),
                [](Xaml::DependencyObject const& sender, auto const&) { orient(sender.as<View>()); });
            orient(part);
        }
        if (SelectedItem()) sync_to_view();
        else sync_from_view();
    }

    uint32_t SelectorBar::index_of(Item const& item)
    {
        uint32_t index{};
        if (!Items().IndexOf(item, index)) throw hresult_invalid_argument(L"SelectedItem must be an element of Items.");
        return index;
    }

    void SelectorBar::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &SelectedItemDescriptor && next) index_of(next.as<Item>());
    }

    void SelectorBar::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"SelectorBar", L"OnPropertyChanged", true, key.name);
        if (&key == &TemplateDescriptor) detach();
        Control::replaced(key, old, next);
        if (&key != &SelectedItemDescriptor) return;
        sync_to_view();
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::SelectorBar, Controls::SelectorBarSelectionChangedEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.SelectorBar.SelectionChanged",
            self().as<Controls::SelectorBar>(), make<SelectorBarSelectionChangedEventArgs>());
    }

    void SelectorBar::sync_to_view()
    {
        auto item = SelectedItem();
        auto index = item ? index_of(item) : 0u;
        auto part = view.get();
        if (!part || part.SelectedItem() == item) return;
        if (item) part.Select(static_cast<int32_t>(index));
        else part.DeselectAll();
    }

    void SelectorBar::sync_from_view()
    {
        mux::runtime::trace_control(*this, L"SelectorBar", L"OnSelectionChanged");
        if (auto part = view.get())
        {
            auto item = part.SelectedItem().try_as<Item>();
            if (item != SelectedItem()) SelectedItem(item);
        }
    }

    void SelectorBar::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"SelectorBar", L"OnGotFocus", true);
        Control::OnGotFocus(args);
        if (focusable(SelectedItem())) return;
        if (auto part = view.get(); part && part.CurrentItemIndex() >= 0) part.Select(part.CurrentItemIndex());
        if (!SelectedItem())
            for (auto const& item : Items())
                if (focusable(item))
                {
                    SelectedItem(item);
                    break;
                }
    }

    Xaml::Thickness SelectorBar::inset() { return {}; }

    SelectorBar::View SelectorBar::items_view() { return view.get(); }
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
#define WINUI_XAML_SELECTORBAR
#include "xaml/Microsoft.UI.Private.Controls/SelectorBarTestHooks/SelectorBarTestHooks.cpp"
#undef WINUI_XAML_SELECTORBAR
}
