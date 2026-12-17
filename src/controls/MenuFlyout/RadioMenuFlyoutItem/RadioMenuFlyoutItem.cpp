// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUFLYOUTITEM)
    RadioMenuFlyoutItem::RadioMenuFlyoutItem()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::RadioMenuFlyoutItem>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    void RadioMenuFlyoutItem::forget(hstring const& name)
    {
        auto it = selections.find(name);
        if (it != selections.end() && it->second.get() == self()) selections.erase(it);
    }

    void RadioMenuFlyoutItem::select()
    {
        if (!IsChecked()) return;
        auto& selection = selections[GroupName()];
        auto previous = selection.get();
        auto item = self().as<Controls::RadioMenuFlyoutItem>();
        selection = item;
        // Publish before unchecking. Reentrant property callbacks may select another item.
        if (previous && previous != item) previous.IsChecked(false);
    }

    void RadioMenuFlyoutItem::changing_root(bool live)
    {
        MenuFlyoutItem::changing_root(live);
        // A composition host can skip Loaded when the item has no listeners.
        // Restore the group even when a flyout reuses an already checked item.
        if (live) select();
        else forget(GroupName());
    }

    void RadioMenuFlyoutItem::invoke()
    {
        if (!enabled()) return;
        IsChecked(true);
        MenuFlyoutItem::invoke();
    }

    void RadioMenuFlyoutItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        MenuFlyoutItem::replaced(key, old, next);
        if (&key == &GroupNameDescriptor) forget(unbox_value<hstring>(old));
        if (&key == &GroupNameDescriptor || &key == &IsCheckedDescriptor)
        {
            if (IsChecked()) select();
            else forget(GroupName());
            update_state(true);
        }
    }
#else
#include "Controls.RadioMenuFlyoutItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    std::optional<bool> RadioMenuFlyoutItem::check_state() { return IsChecked(); }
}
#endif
