// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_LOOPINGSELECTORPEERS)
    LoopingSelector::Peer LoopingSelector::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::LoopingSelectorAutomationPeer>(
            self().as<Primitives::LoopingSelector>()).as<Peer>();
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelector/LoopingSelector.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorItem/LoopingSelectorItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorPanel/LoopingSelectorPanel.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/SelectionChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    LoopingSelector::~LoopingSelector()
    {
        try { if (token) Items().as<Observable>().VectorChanged(token); }
        catch (...) { /* The source may have disconnected during shutdown. */ }
    }

    int32_t LoopingSelector::normalized(int64_t index)
    {
        auto items = Items();
        int64_t count = items ? items.Size() : 0;
        if (!count) return -1;
        if (ShouldLoop()) return int32_t((index % count + count) % count);
        return int32_t(std::clamp<int64_t>(index, 0, count - 1));
    }

    void LoopingSelector::select(int64_t requested, std::optional<Object> previous)
    {
        if (changing) return;
        auto before = previous.value_or(SelectedItem());
        auto index = normalized(requested);
        Object item = index < 0 ? nullptr : Items().GetAt(index);
        changing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ changing };
        SelectedIndex(index);
        SelectedItem(item);
        update_rows();
        changing = false;
        if (item != before)
            raise<Controls::SelectionChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.LoopingSelector.SelectionChanged",
                self(), Controls::implementation::SelectionChangedEventArgs::create(self(), before, item));
    }

    void LoopingSelector::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (changing) return;
        if (&key == &ItemsDescriptor)
        {
            if (token) old.as<Observable>().VectorChanged(std::exchange(token, event_token{}));
            if (auto source = next.try_as<Observable>())
                token = source.VectorChanged([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto owner = weak.get()) owner->select(std::max(0, owner->SelectedIndex()));
                });
            select(std::max(0, SelectedIndex()));
        }
        else if (&key == &SelectedIndexDescriptor) select(SelectedIndex());
        else if (&key == &SelectedItemDescriptor)
        {
            auto items = Items();
            if (!items) return;
            uint32_t index{};
            if (items.IndexOf(next, index)) select(index, old);
            else select(SelectedIndex(), old);
        }
        else if (&key == &ItemHeightDescriptor || &key == &ItemWidthDescriptor ||
            &key == &ShouldLoopDescriptor || &key == &ItemTemplateDescriptor) update_rows();
    }

    Xaml::UIElement LoopingSelector::default_content()
    {
        auto view = make_self<LoopingSelectorPanel>().as<Primitives::LoopingSelectorPanel>();
        panel = view;
        update_rows();
        return view;
    }

    void LoopingSelector::update_rows()
    {
        auto view = panel.get();
        if (!view) return;
        auto children = view.Children();
        children.Clear();
        auto items = Items();
        if (!items || !items.Size()) return;
        auto selected = SelectedIndex();
        for (int delta = -2; delta <= 2; ++delta)
        {
            int64_t requested = int64_t(selected) + delta;
            auto index = normalized(requested);
            auto row = make_self<LoopingSelectorItem>().as<Primitives::LoopingSelectorItem>();
            row.Height(std::max(1, ItemHeight()));
            if (ItemWidth() > 0) row.Width(ItemWidth());
            if (index == requested || ShouldLoop())
            {
                get_self<LoopingSelectorItem>(row)->index = index;
                row.ContentTemplate(ItemTemplate());
                row.Content(items.GetAt(index));
                row.Opacity(delta ? 0.55 : 1);
                row.Tapped([weak = get_weak(), index](auto const&, Input::TappedRoutedEventArgs const& args)
                {
                    if (auto owner = weak.get()) owner->select(index);
                    args.Handled(true);
                });
            }
            children.Append(row);
        }
    }

    void LoopingSelector::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        auto code = args.Key();
        if (code == Key::Up) select(int64_t(SelectedIndex()) - 1);
        else if (code == Key::Down) select(int64_t(SelectedIndex()) + 1);
        else if (code == Key::Home) select(0);
        else if (code == Key::End && Items()) select(int64_t(Items().Size()) - 1);
        else return;
        args.Handled(true);
    }

    void LoopingSelector::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        auto delta = args.GetCurrentPoint(self()).Properties().MouseWheelDelta();
        if (!delta) return;
        select(int64_t(SelectedIndex()) + (delta < 0 ? 1 : -1));
        args.Handled(true);
    }

    int32_t LoopingSelector::DefaultSelectedIndex() { return -1; }

    bool LoopingSelector::DefaultShouldLoop() { return true; }

    int32_t LoopingSelector::DefaultItemHeight() { return 44; }
}
#endif
