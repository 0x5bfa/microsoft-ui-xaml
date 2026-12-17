// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"

#include "Controls.Primitives.LayoutInformation.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct LayoutInformation : LayoutInformationT<LayoutInformation>
    {
        using Element = Xaml::UIElement;
        using Node = Xaml::implementation::UIElement;
        static Element GetLayoutExceptionElement(IInspectable const& dispatcher);
        static winrt::Windows::Foundation::Rect GetLayoutSlot(Xaml::FrameworkElement const& element);
        static winrt::Windows::Foundation::Size GetAvailableSize(Element const& element);
    };
}
