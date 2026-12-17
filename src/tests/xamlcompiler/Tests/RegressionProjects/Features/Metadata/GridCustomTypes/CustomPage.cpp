// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#include "pch.h"
#include "CustomPage.h"
#include "CustomPage.xaml.g.hpp"
#include "CustomPage.g.cpp"

namespace winrt::Private::Tests::Controls::GridIntegrationTests::implementation
{
    CustomPage::CustomPage()
    {
        InitializeComponent();
    }

    template struct CustomPageT<CustomPage>;
}
