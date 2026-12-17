// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.VirtualizingLayout.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void VirtualizingLayout::InitializeForContextCore(TypedContext const&) {}

    void VirtualizingLayout::UninitializeForContextCore(TypedContext const& context) { context.LayoutState(nullptr); }

    VirtualizingLayout::Size VirtualizingLayout::MeasureOverride(TypedContext const&, Size const&) { return {}; }

    VirtualizingLayout::Size VirtualizingLayout::ArrangeOverride(TypedContext const&, Size const& finalSize) { return finalSize; }

    void VirtualizingLayout::OnItemsChangedCore(TypedContext const&, Object const&, Interop::NotifyCollectionChangedEventArgs const&)
    {
            InvalidateMeasure();
        }
}
