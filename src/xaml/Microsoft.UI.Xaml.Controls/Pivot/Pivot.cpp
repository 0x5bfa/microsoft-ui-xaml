// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_PIVOTPEERS)
    Pivot::Peer Pivot::OnCreateAutomationPeer()
    {
        return Automation::Peers::PivotAutomationPeer(self().as<Controls::Pivot>());
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Pivot/Pivot.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Pivot/PivotItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/SelectionChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_PIVOT
#include "xaml/Microsoft.UI.Xaml.Controls/Pivot/PivotItem.cpp"
#undef WINUI_XAML_PIVOT

    void Pivot::notify(std::wstring_view name, Controls::PivotItem const& page)
    {
        if (!page) return;
        Controls::PivotItemEventArgs args;
        args.Item(page);
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::Pivot, Controls::PivotItemEventArgs>>(
            name, self().as<Controls::Pivot>(), args);
    }

    void Pivot::display(Controls::PivotItem const& page)
    {
        auto previous = active.get();
        if (page != previous)
        {
            notify(L"Microsoft.UI.Xaml.Controls.Pivot.PivotItemUnloading", previous);
            if (previous) previous.Visibility(Xaml::Visibility::Collapsed);
            active = page;
            notify(L"Microsoft.UI.Xaml.Controls.Pivot.PivotItemUnloaded", previous);
            notify(L"Microsoft.UI.Xaml.Controls.Pivot.PivotItemLoading", page);
        }
        for (auto const& slot : slots)
            if (slot)
            {
                auto element = slot->container.get().as<Visual>();
                element.Visibility(element == page ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            }
        if (page != previous) notify(L"Microsoft.UI.Xaml.Controls.Pivot.PivotItemLoaded", page);
    }

    int32_t Pivot::index_of(Object const& item)
    {
        auto source = Items();
        for (uint32_t i = 0; i < source.Size(); ++i)
            if (mux::runtime::same_item(source.GetAt(i), item)) return int32_t(i);
        return -1;
    }

    void Pivot::select(int32_t index)
    {
        pendingIndex = index;
        if (selecting) return;
        selecting = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ selecting };
        while (pendingIndex)
        {
            auto next = *std::exchange(pendingIndex, std::nullopt);
            auto source = Items();
            if (!source.Size()) next = -1;
            else next = std::clamp(next, 0, int32_t(source.Size()) - 1);
            Object value = next < 0 ? nullptr : source.GetAt(next);
            auto before = current.get();
            current.set(value);
            if (SelectedIndex() != next) SelectedIndex(next);
            if (SelectedItem() != value) SelectedItem(value);
            if (before != value)
                raise<Controls::SelectionChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Pivot.SelectionChanged",
                    self(), SelectionChangedEventArgs::create(self(), before, value));
            if (!pendingIndex)
            {
                display(ContainerFromIndex(next).try_as<Controls::PivotItem>());
                update_headers();
            }
        }
    }

    void Pivot::refresh_items()
    {
        auto index = index_of(current.get());
        ItemsControl::refresh_items();
        select(index < 0 ? SelectedIndex() : index);
    }

    void Pivot::replaced(Property const& key, Object const& old, Object const& value)
    {
        ItemsControl::replaced(key, old, value);
        if (&key == &SelectedIndexDescriptor) select(SelectedIndex());
        else if (&key == &SelectedItemDescriptor) select(index_of(value));
        else if (&key == &TitleDescriptor || &key == &TitleTemplateDescriptor || &key == &HeaderTemplateDescriptor ||
            &key == &LeftHeaderDescriptor || &key == &LeftHeaderTemplateDescriptor || &key == &RightHeaderDescriptor ||
            &key == &RightHeaderTemplateDescriptor || &key == &HeaderFocusVisualPlacementDescriptor ||
            &key == &IsLockedDescriptor || &key == &IsHeaderItemsCarouselEnabledDescriptor) update_headers();
    }

    Xaml::UIElement Pivot::default_content()
    {
        Controls::StackPanel root;
        Controls::ContentPresenter caption;
        Primitives::PivotHeaderPanel strip;
        Primitives::PivotPanel pages;
        title = caption;
        headers = strip;
        root.Children().Append(caption);
        root.Children().Append(strip);
        root.Children().Append(pages);
        generate(pages);
        select(SelectedIndex());
        return root;
    }

    void Pivot::update_headers()
    {
        auto strip = headers.get();
        if (!strip) return;
        if (auto caption = title.get())
        {
            caption.ContentTemplate(TitleTemplate());
            caption.Content(Title());
        }
        auto children = strip.Children();
        for (auto const& old : children)
        {
            if (auto presenter = old.try_as<Controls::ContentPresenter>()) presenter.Content(nullptr);
            if (auto button = old.try_as<Primitives::PivotHeaderItem>()) button.Content(nullptr);
        }
        children.Clear();
        auto extra = [&](Object const& value, Xaml::DataTemplate const& blueprint)
        {
            if (!value) return;
            Controls::ContentPresenter presenter;
            presenter.ContentTemplate(blueprint);
            presenter.Content(value);
            children.Append(presenter);
        };
        extra(LeftHeader(), LeftHeaderTemplate());
        auto count = int32_t(Items().Size());
        for (int32_t position = 0; position < count; ++position)
        {
            auto index = IsHeaderItemsCarouselEnabled() ? (std::max(0, SelectedIndex()) + position) % count : position;
            auto item = Items().GetAt(index);
            auto page = item.try_as<Controls::PivotItem>();
            Primitives::PivotHeaderItem header;
            header.ContentTemplate(HeaderTemplate());
            header.Content(page ? page.Header() : item);
            header.Padding({ 12, 4, 12, 4 });
            header.IsTabStop(HeaderFocusVisualPlacement() == PivotHeaderFocusVisualPlacement::ItemHeaders ||
                index == SelectedIndex());
            header.Opacity(index == SelectedIndex() ? 1.0 : 0.6);
            header.Tapped([weak = get_weak(), index](auto const&, Input::TappedRoutedEventArgs const& args)
            {
                if (auto owner = weak.get(); owner && !owner->IsLocked())
                {
                    owner->select(index);
                    args.Handled(true);
                }
            });
            children.Append(header);
        }
        extra(RightHeader(), RightHeaderTemplate());
    }

    void Pivot::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        int32_t count = int32_t(Items().Size());
        if (IsLocked() || !count) return;
        auto key = args.Key();
        auto index = SelectedIndex();
        if (key == Key::Home) index = 0;
        else if (key == Key::End) index = count - 1;
        else if (key == Key::Right || key == Key::Left)
        {
            auto rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
            index += (key == Key::Right) != rtl ? 1 : -1;
            if (IsHeaderItemsCarouselEnabled()) index = (index + count) % count;
        }
        else return;
        select(index);
        args.Handled(true);
    }

    bool Pivot::DefaultIsHeaderItemsCarouselEnabled() { return true; }

    int32_t Pivot::DefaultSelectedIndex() { return -1; }

    bool Pivot::IsItemItsOwnContainerOverride(Object const& item) { return !!item.try_as<Controls::PivotItem>(); }

    Pivot::Container Pivot::GetContainerForItemOverride() { return Controls::PivotItem{}; }
}
#endif
