// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#include "pch.h"
#include "XamlCompilerPage.h"
#include "XamlCompilerPage.xaml.g.hpp"
#include "XamlCompilerPage.g.cpp"

namespace winrt::CustomTypes::implementation
{
    XamlCompilerPage::XamlCompilerPage()
    {
        InitializeComponent();
    }

    hstring XamlCompilerPage::foo()
    {
        return m_foo;
    }

    void XamlCompilerPage::foo(hstring const& value)
    {
        m_foo = value;
    }

    template struct XamlCompilerPageT<XamlCompilerPage>;
}
