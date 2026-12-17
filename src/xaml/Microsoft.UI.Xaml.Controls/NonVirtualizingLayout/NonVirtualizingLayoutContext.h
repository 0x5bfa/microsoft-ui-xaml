// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NonVirtualizingLayoutContext.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NonVirtualizingLayoutContext : generated::NonVirtualizingLayoutContextT<NonVirtualizingLayoutContext>
    {
        using Elements = winrt::Windows::Foundation::Collections::IVectorView<Xaml::UIElement>;
        Elements Children() { return overridable().ChildrenCore(); }
        virtual Elements ChildrenCore();
    };
}
