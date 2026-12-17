// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NonVirtualizingLayout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NonVirtualizingLayout : generated::NonVirtualizingLayoutT<NonVirtualizingLayout>
    {
        using TypedContext = Controls::NonVirtualizingLayoutContext;
        virtual void InitializeForContextCore(TypedContext const&) {}
        virtual void UninitializeForContextCore(TypedContext const& context) { context.LayoutState(nullptr); }
        virtual Size MeasureOverride(TypedContext const&, Size const&) { return {}; }
        virtual Size ArrangeOverride(TypedContext const&, Size const& finalSize) { return finalSize; }
    };
}
