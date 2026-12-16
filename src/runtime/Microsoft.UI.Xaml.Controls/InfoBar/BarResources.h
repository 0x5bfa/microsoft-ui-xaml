// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Settings/XamlOptionalChanges/XamlOptionalChanges.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    inline winrt::Windows::Foundation::Uri bar_style_uri()
    {
        const bool optimized = Settings::implementation::XamlOptionalChanges::IsChangeEnabled(Settings::XamlChangeId::DefaultStyleOptimizations);
        return winrt::Windows::Foundation::Uri(optimized ?
            L"ms-appx:///Microsoft.UI.Xaml/Themes/generic_perf2026.xaml" : L"ms-appx:///Microsoft.UI.Xaml/Themes/generic.xaml");
    }

    inline hstring bar_resource(hstring const& key, hstring const& fallback)
    {
        return mux::runtime::localized_string(key, fallback);
    }
}
