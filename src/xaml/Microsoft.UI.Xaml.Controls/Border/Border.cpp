// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "Border.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Xaml::Thickness Border::inset()
    {
        auto padding = Padding();
        auto border = BorderThickness();
        return { padding.Left + border.Left, padding.Top + border.Top,
            padding.Right + border.Right, padding.Bottom + border.Bottom };
    }

    void Border::Child(Visual const& value)
    {
        auto old = Child();
        if (old == value) return;
        if (value) validate_child(value);
        child.set(value);
        if (old) orphan(old);
        if (value) adopt(value);
    }

    void Border::paint(Surface& dst, Rect const& r, double alpha)
    {
        dst.box(r, Background(), BorderBrush(), BorderThickness(), alpha, CornerRadius(), BackgroundSizing());
    }

    Border::Visual Border::Child() { return child.get(); }

    Border::Visuals Border::children() { return Child() ? Visuals{ Child() } : Visuals{}; }

    Xaml::BrushTransition Border::BackgroundTransition() { return backgroundTransition; }

    void Border::BackgroundTransition(Xaml::BrushTransition const& value) { backgroundTransition = value; }
}
