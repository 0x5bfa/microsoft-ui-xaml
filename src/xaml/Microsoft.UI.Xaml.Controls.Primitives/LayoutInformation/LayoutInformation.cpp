// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.LayoutInformation.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    LayoutInformation::Element LayoutInformation::GetLayoutExceptionElement(IInspectable const& dispatcher)
    {
            auto element = Node::layoutFailure.get();
            return element && (!dispatcher || dispatcher == element.DispatcherQueue()) ? element : nullptr;
        }

    winrt::Windows::Foundation::Rect LayoutInformation::GetLayoutSlot(Xaml::FrameworkElement const& element)
    {
            if (!element) throw hresult_invalid_argument();
            auto& node = Node::node(element);
            node.tracking.check_thread();
            return node.layoutSlot;
        }

    winrt::Windows::Foundation::Size LayoutInformation::GetAvailableSize(Element const& element)
    {
            if (!element) throw hresult_invalid_argument();
            auto& node = Node::node(element);
            node.tracking.check_thread();
            return node.availableSize;
        }
}
