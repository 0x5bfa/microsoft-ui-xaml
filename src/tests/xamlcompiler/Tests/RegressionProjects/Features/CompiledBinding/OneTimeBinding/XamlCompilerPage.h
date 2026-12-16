// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "XamlCompilerPage.g.h"

namespace winrt::CustomTypes::implementation
{
    struct XamlCompilerPage : XamlCompilerPageT<XamlCompilerPage>
    {
        XamlCompilerPage();

        hstring foo();
        void foo(hstring const& value);

    private:
        hstring m_foo{ L"Chester" };
    };
}

namespace winrt::CustomTypes::factory_implementation
{
    struct XamlCompilerPage : XamlCompilerPageT<XamlCompilerPage, implementation::XamlCompilerPage>
    {
    };
}
