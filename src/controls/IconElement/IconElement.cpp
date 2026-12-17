// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    void IconElement::set_child(Xaml::FrameworkElement const& next)
    {
        if (child.get() == next) return;
        if (next) validate_child(next);
        if (auto old = child.get()) orphan(old);
        child.set(next);
        if (next) adopt(next);
    }

    Controls::TextBlock IconElement::glyph()
    {
        auto value = child.get().try_as<Controls::TextBlock>();
        if (!value)
        {
            value = Controls::TextBlock();
            value.VerticalAlignment(Xaml::VerticalAlignment::Center);
            value.TextAlignment(Xaml::TextAlignment::Center);
            set_child(value);
        }
        if (auto brush = Foreground()) value.Foreground(brush);
        else value.ClearValue(Controls::TextBlock::ForegroundProperty());
        return value;
    }
#else
#include "Controls.IconElement.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    IconElement::Visuals IconElement::children() { return child.get() ? Visuals{ child.get() } : Visuals{}; }
}
#endif
