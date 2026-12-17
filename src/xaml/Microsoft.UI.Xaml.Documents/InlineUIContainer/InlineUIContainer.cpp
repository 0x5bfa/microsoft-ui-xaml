// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Documents.InlineUIContainer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    Xaml::UIElement InlineUIContainer::Child() { return child.get(); }

    void InlineUIContainer::Child(Xaml::UIElement const& value)
    {
            if (child.get() == value) return;
            child.set(value);
            invalidate();
        }

    void InlineUIContainer::OnDisconnectVisualChildren() { Child(nullptr); }
}
