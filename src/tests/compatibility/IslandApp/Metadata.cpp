// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "pch.h"
#include "View.h"
#include "View.xaml.g.hpp"
#include "View.g.cpp"
#include "Metric.g.h"

namespace winrt::LegacyApp::implementation
{
    struct Metric : MetricT<Metric>
    {
        hstring Label() { return label; }
        void Label(hstring const& value) { label = value; }
        hstring label;
    };
}

namespace winrt::LegacyApp::factory_implementation
{
    struct Metric : MetricT<Metric, implementation::Metric> {};
}

#include "Metric.g.cpp"
#include "XamlMetaDataProvider.h"
#include "XamlMetaDataProvider.g.cpp"
#include "XamlTypeInfo.g.cpp"
#include "XamlTypeInfo.Impl.g.cpp"

ui::Markup::IXamlMetadataProvider metadata_provider()
{
    return winrt::make<winrt::LegacyApp::implementation::XamlMetaDataProvider>();
}

bool verify_custom_resource()
{
    auto dictionary = ui::ResourceDictionary();
    ui::Application::LoadComponent(dictionary, winrt::Windows::Foundation::Uri(L"ms-appx:///Custom.xaml"));
    auto key = winrt::box_value(L"answer");
    auto value = dictionary.Lookup(key).as<winrt::LegacyApp::Metric>();
    return value && value.Label() == L"From XBF" && value == dictionary.Lookup(key);
}
