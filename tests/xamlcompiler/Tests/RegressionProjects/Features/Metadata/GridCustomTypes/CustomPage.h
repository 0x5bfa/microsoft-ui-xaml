// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "CustomPage.g.h"

namespace winrt::Private::Tests::Controls::GridIntegrationTests::implementation
{
    struct CustomPage : CustomPageT<CustomPage>
    {
        CustomPage();
    };
}

namespace winrt::Private::Tests::Controls::GridIntegrationTests::factory_implementation
{
    struct CustomPage : CustomPageT<CustomPage, implementation::CustomPage>
    {
    };
}
