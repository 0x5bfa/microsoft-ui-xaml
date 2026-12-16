// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "CustomGrid.g.h"

namespace winrt::Private::Tests::Controls::GridIntegrationTests::implementation
{
    struct CustomGrid : CustomGridT<CustomGrid>
    {
        void ArrangeWithoutMeasure(Windows::Foundation::Size const& finalSize);
        Windows::Foundation::Size ArrangeOverride(Windows::Foundation::Size const& finalSize);
    };
}

namespace winrt::Private::Tests::Controls::GridIntegrationTests::factory_implementation
{
    struct CustomGrid : CustomGridT<CustomGrid, implementation::CustomGrid>
    {
    };
}
