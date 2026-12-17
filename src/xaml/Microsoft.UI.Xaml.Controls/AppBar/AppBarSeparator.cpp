// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_APPBARBUTTON)
    Object AppBarSeparator::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return Control::initial(key);
    }

    Xaml::UIElement AppBarSeparator::default_content()
    {
        Controls::Border line;
        line.Background(Media::SolidColorBrush({ 96, 128, 128, 128 }));
        return line;
    }

    void AppBarSeparator::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &IsCompactDescriptor || &key == &IsInOverflowDescriptor) update_state(true);
    }

    void AppBarSeparator::update_state(bool transitions)
    {
        if (!applied) return;
        if (Template()) go_to_state(IsInOverflow() ? L"Overflow" : IsCompact() ? L"Compact" : L"FullSize", transitions);
        else if (auto line = visual.get().try_as<Controls::Border>())
        {
            line.Width(IsInOverflow() ? NAN : 1.);
            line.Height(IsInOverflow() ? 1. : 24.);
            line.Margin(IsInOverflow() ? Xaml::Thickness{ 0, 4, 0, 4 } : Xaml::Thickness{ 8, 12, 8, 12 });
        }
    }
#else
#include "Controls.AppBarSeparator.factory.g.inl"
#endif
