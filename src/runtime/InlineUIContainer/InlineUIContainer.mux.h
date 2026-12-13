// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.InlineUIContainer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct InlineUIContainer : generated::InlineUIContainerT<InlineUIContainer>
    {
        Xaml::UIElement Child() { return child.get(); }
        void Child(Xaml::UIElement const& value)
        {
            if (child.get() == value) return;
            child.set(value);
            invalidate();
        }
        void OnDisconnectVisualChildren() override { Child(nullptr); }
        mux::runtime::tracker_ref<Xaml::UIElement> child{ tracking };
    };
}
