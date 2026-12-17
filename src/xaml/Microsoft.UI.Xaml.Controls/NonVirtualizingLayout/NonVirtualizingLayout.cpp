// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.NonVirtualizingLayout.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void NonVirtualizingLayout::InitializeForContextCore(TypedContext const&) {}

    void NonVirtualizingLayout::UninitializeForContextCore(TypedContext const& context) { context.LayoutState(nullptr); }

    NonVirtualizingLayout::Size NonVirtualizingLayout::MeasureOverride(TypedContext const&, Size const&) { return {}; }

    NonVirtualizingLayout::Size NonVirtualizingLayout::ArrangeOverride(TypedContext const&, Size const& finalSize) { return finalSize; }
}
