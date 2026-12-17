// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewList.h"
#include "xaml/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewItem::TreeViewItem()
    {
        initialize(TreeViewItemTemplateSettingsDescriptor, make_self<SettingsImpl>().as<Settings>());
    }

    TreeViewItem::Peer TreeViewItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::TreeViewItemAutomationPeer(self().as<Controls::TreeViewItem>());
    }

    void TreeViewItem::bind_node(Tree const& owner, Node const& value)
    {
        current = value;
        tree = owner;
        cycled = false;
        if (!value) { drag_count_tree(0); return; }
        if (owner && owner.ItemsSource())
        {
            get_self<TreeViewNode>(value)->items_source(ItemsSource());
            value.HasUnrealizedChildren(HasUnrealizedChildren());
            if (GetBindingExpression(IsExpandedProperty()) && value.IsExpanded() != IsExpanded()) sync_to_node();
        }
        refresh();
    }

    void TreeViewItem::sync_to_node()
    {
        // A bound IsExpanded can change while the row is being measured.
        // Change the flat list outside that layout pass.
        auto apply = [weak = get_weak(), target = current, expanded = IsExpanded()]
        {
            if (auto row = weak.get())
                if (auto value = target.get(); value && row->current.get() == value && row->IsExpanded() == expanded)
                    value.IsExpanded(expanded);
        };
        if (auto queue = DispatcherQueue(); !queue || !queue.TryEnqueue(apply)) apply();
    }

    void TreeViewItem::drag_count_tree(int32_t count)
    {
        get_self<SettingsImpl>(TreeViewItemTemplateSettings())->update(
            SettingsImpl::DragItemsCountDescriptor, Source::Inherited, box_value(count));
    }

    void TreeViewItem::refresh()
    {
        auto target = current.get();
        if (updating || !target) return;
        updating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ updating };
        auto owner = tree.get();
        auto multi = owner && owner.SelectionMode() == TreeViewSelectionMode::Multiple;
        auto state = get_self<TreeViewNode>(target)->selection;
        bool expanded = target.IsExpanded();
        bool full = state == TreeViewNode::Selection::Full;
        if (!GetBindingExpression(IsExpandedProperty()) && IsExpanded() != expanded) IsExpanded(expanded);
        update(GlyphOpacityDescriptor, Source::Inherited, box_value(target.HasChildren() ? 1.0 : 0.0));
        auto settings = TreeViewItemTemplateSettings();
        auto impl = get_self<SettingsImpl>(settings);
        impl->update(SettingsImpl::ExpandedGlyphVisibilityDescriptor, Source::Inherited,
            box_value(expanded ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed));
        impl->update(SettingsImpl::CollapsedGlyphVisibilityDescriptor, Source::Inherited,
            box_value(expanded ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible));
        impl->update(SettingsImpl::IndentationDescriptor, Source::Inherited,
            box_value(Xaml::Thickness{ target.Depth() * 16.0, 0, 0, 0 }));
        if (auto root = panel.get()) root.Margin(settings.Indentation());
        if (auto text = glyph.get())
        {
            text.Text(expanded ? ExpandedGlyph() : CollapsedGlyph());
            text.FontSize(GlyphSize());
            text.Foreground(GlyphBrush() ? GlyphBrush() : Foreground());
            text.Opacity(GlyphOpacity());
        }
        if (auto box = check.get())
        {
            box.Visibility(multi ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (state == TreeViewNode::Selection::Partial) box.IsChecked(nullptr);
            else box.IsChecked(full);
        }
        if (applied && visual.get())
            Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), !multi ? L"TreeViewMultiSelectDisabled" :
                full ? L"TreeViewMultiSelectEnabledSelected" : L"TreeViewMultiSelectEnabledUnselected", false);
    }

    void TreeViewItem::replaced(Property const& key, Object const& old, Object const& value)
    {
        ListViewItem::replaced(key, old, value);
        if (&key == &IsExpandedDescriptor)
        {
            if (auto automation = peer.get())
            {
                using State = Automation::ExpandCollapseState;
                automation.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                    box_value(IsExpanded() ? State::Collapsed : State::Expanded),
                    box_value(IsExpanded() ? State::Expanded : State::Collapsed));
            }
        }
        auto target = current.get();
        if (updating || !target) return;
        if (&key == &IsSelectedDescriptor)
        {
            if (auto owner = tree.get(); owner && owner.SelectionMode() == TreeViewSelectionMode::Multiple)
                if (auto impl = get_self<TreeView>(owner); !impl->syncing) impl->select(target, IsSelected());
        }
        else if (&key == &IsExpandedDescriptor && IsExpanded() != target.IsExpanded()) sync_to_node();
        else if (&key == &HasUnrealizedChildrenDescriptor) target.HasUnrealizedChildren(HasUnrealizedChildren());
        else if (&key == &ItemsSourceDescriptor) get_self<TreeViewNode>(target)->items_source(value);
        else if (&key == &ExpandedGlyphDescriptor || &key == &CollapsedGlyphDescriptor || &key == &GlyphBrushDescriptor ||
            &key == &GlyphSizeDescriptor || &key == &GlyphOpacityDescriptor || &key == &ForegroundDescriptor) refresh();
    }

    TreeViewItem::Visual TreeViewItem::default_content()
    {
        Controls::StackPanel root;
        root.Orientation(Orientation::Horizontal);
        root.MinHeight(44);
        Xaml::VisualStateGroup group;
        get_self<Xaml::implementation::VisualStateGroup>(group)->name = L"TreeViewMultiSelectStates";
        for (auto name : { L"TreeViewMultiSelectDisabled", L"TreeViewMultiSelectEnabledSelected",
            L"TreeViewMultiSelectEnabledUnselected" })
        {
            Xaml::VisualState state;
            get_self<Xaml::implementation::VisualState>(state)->name = name;
            group.States().Append(state);
        }
        Xaml::VisualStateManager::GetVisualStateGroups(root).Append(group);
        panel = root;
        Controls::CheckBox box;
        box.Name(L"MultiSelectCheckBox");
        box.IsTabStop(false);
        box.MinWidth(32);
        box.Visibility(Xaml::Visibility::Collapsed);
        Controls::TextBlock text;
        text.Name(L"ExpandCollapseChevron");
        text.Width(40);
        text.TextAlignment(Xaml::TextAlignment::Center);
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        text.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
        glyph = text;
        root.Children().Append(box);
        root.Children().Append(text);
        if (auto content = ContentControl::default_content())
        {
            if (auto element = content.try_as<Element>()) element.VerticalAlignment(Xaml::VerticalAlignment::Center);
            root.Children().Append(content);
        }
        connect_parts(text, box);
        refresh();
        return root;
    }

    void TreeViewItem::OnApplyTemplate()
    {
        ListViewItem::OnApplyTemplate();
        if (Template())
        {
            panel = nullptr;
            glyph = nullptr;
            connect_parts(GetTemplateChild(L"ExpandCollapseChevron").try_as<Visual>(),
                GetTemplateChild(L"MultiSelectCheckBox").try_as<Controls::CheckBox>());
        }
        refresh();
    }

    void TreeViewItem::connect_parts(Visual const& arrow, Controls::CheckBox const& box)
    {
        if (auto old = chevron.get()) old.PointerPressed(pressedToken);
        if (auto old = check.get())
        {
            old.Checked(checkedToken);
            old.Unchecked(uncheckedToken);
        }
        check = box;
        chevron = arrow;
        if (arrow)
            pressedToken = arrow.PointerPressed([weak = get_weak()](auto const&, Input::PointerRoutedEventArgs const& args)
            {
                if (auto row = weak.get())
                    if (auto target = row->current.get(); target && target.HasChildren())
                    {
                        args.Handled(true);
                        target.IsExpanded(!target.IsExpanded());
                    }
            });
        if (box)
        {
            auto toggle = [weak = get_weak()](auto const& sender, auto const&)
            {
                if (auto row = weak.get(); row && !row->updating)
                    if (auto owner = row->tree.get())
                    {
                        auto value = sender.template as<Controls::CheckBox>().IsChecked();
                        if (value) get_self<TreeView>(owner)->select(row->current.get(), value.Value());
                    }
            };
            checkedToken = box.Checked(toggle);
            uncheckedToken = box.Unchecked(toggle);
        }
    }

    void TreeViewItem::OnLostFocus(Xaml::RoutedEventArgs const& args)
    {
        cycled = false;
        ListViewItem::OnLostFocus(args);
    }

    void TreeViewItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        auto target = current.get();
        auto owner = tree.get();
        if (owner && target && !args.Handled())
        {
            auto key = args.Key();
            auto impl = get_self<TreeView>(owner);
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            bool horizontal = key == Key::Left || key == Key::Right;
            if (alt && shift && !ctrl && owner.CanReorderItems() && (horizontal || key == Key::Up || key == Key::Down))
            {
                impl->reorder(target, key == Key::Right || key == Key::Down);
                args.Handled(true);
            }
            else if (horizontal && !ctrl && !alt && !shift)
            {
                bool expand = (key == Key::Right) != (FlowDirection() == Xaml::FlowDirection::RightToLeft);
                if (expand && target.HasChildren() && !target.IsExpanded()) target.IsExpanded(true);
                else if (expand && target.Children().Size()) impl->focus(target.Children().GetAt(0));
                else if (!expand && target.IsExpanded()) target.IsExpanded(false);
                else if (!expand && target.Depth() > 0) impl->focus(target.Parent());
                args.Handled(true);
            }
            else if (owner.SelectionMode() == TreeViewSelectionMode::Multiple &&
                (key == Key::Space || args.OriginalKey() == Key::GamepadA))
            {
                if (args.OriginalKey() == Key::GamepadA && target.HasChildren() && !cycled)
                {
                    target.IsExpanded(!target.IsExpanded());
                    cycled = true;
                }
                else
                {
                    bool select = get_self<TreeViewNode>(target)->selection != TreeViewNode::Selection::Full;
                    impl->select(target, select);
                    cycled = select;
                }
                args.Handled(true);
            }
        }
        if (!args.Handled()) ListViewItem::OnKeyDown(args);
    }

    double TreeViewItem::DefaultGlyphOpacity() { return 1.0; }

    double TreeViewItem::DefaultGlyphSize() { return 8.0; }

    hstring TreeViewItem::DefaultExpandedGlyph() { return L"\uE70D"; }

    hstring TreeViewItem::DefaultCollapsedGlyph() { return L"\uE76C"; }
}
