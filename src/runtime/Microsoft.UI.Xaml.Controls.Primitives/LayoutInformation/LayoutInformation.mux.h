// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

#include "Controls.Primitives.LayoutInformation.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct LayoutInformation : LayoutInformationT<LayoutInformation>
    {
        using Element = Xaml::UIElement;
        using Node = Xaml::implementation::UIElement;
        static Element GetLayoutExceptionElement(IInspectable const& dispatcher)
        {
            auto element = Node::layoutFailure.get();
            return element && (!dispatcher || dispatcher == element.DispatcherQueue()) ? element : nullptr;
        }
        static winrt::Windows::Foundation::Rect GetLayoutSlot(Xaml::FrameworkElement const& element)
        {
            if (!element) throw hresult_invalid_argument();
            auto& node = Node::node(element);
            node.tracking.check_thread();
            return node.layoutSlot;
        }
        static winrt::Windows::Foundation::Size GetAvailableSize(Element const& element)
        {
            if (!element) throw hresult_invalid_argument();
            auto& node = Node::node(element);
            node.tracking.check_thread();
            return node.availableSize;
        }
    };
}
