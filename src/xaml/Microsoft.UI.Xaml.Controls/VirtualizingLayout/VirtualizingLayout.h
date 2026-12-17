// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.VirtualizingLayout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct VirtualizingLayout : generated::VirtualizingLayoutT<VirtualizingLayout>
    {
        using TypedContext = Controls::VirtualizingLayoutContext;
        virtual void InitializeForContextCore(TypedContext const&);
        virtual void UninitializeForContextCore(TypedContext const& context);
        virtual Size MeasureOverride(TypedContext const&, Size const&);
        virtual Size ArrangeOverride(TypedContext const&, Size const& finalSize);
        virtual void OnItemsChangedCore(TypedContext const&, Object const&, Interop::NotifyCollectionChangedEventArgs const&);
    };
}
