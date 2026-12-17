// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUFLYOUTITEMBASE)
    MenuFlyoutSeparator::Visual MenuFlyoutSeparator::default_content()
    {
        Controls::Border line;
        line.Height(1);
        line.Margin({ 0, 4, 0, 4 });
        line.Background(Media::SolidColorBrush({ 96, 128, 128, 128 }));
        return line;
    }
#else
#include "Controls.MenuFlyoutSeparator.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    MenuFlyoutSeparator::Object MenuFlyoutSeparator::initial(Property const& key)
    {
            if (&key == &IsTabStopDescriptor || &key == &IsHitTestVisibleDescriptor) return box_value(false);
            return MenuFlyoutItemBase::initial(key);
        }

    bool MenuFlyoutSeparator::actionable() const { return false; }
}
#endif
