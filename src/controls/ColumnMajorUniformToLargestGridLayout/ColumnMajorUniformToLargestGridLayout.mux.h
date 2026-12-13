// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ColumnMajorUniformToLargestGridLayout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ColumnMajorUniformToLargestGridLayout : generated::ColumnMajorUniformToLargestGridLayoutT<ColumnMajorUniformToLargestGridLayout>
    {
        void replacing(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(TypedContext const&, Size const&) override;
        Size ArrangeOverride(TypedContext const&, Size const&) override;

    private:
        int32_t columns(int32_t count, float width, float available);
    };
}
