// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>
#include <winrt/Microsoft.UI.Xaml.Settings.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    inline winrt::Windows::Foundation::Uri bar_style_uri()
    {
        bool optimized{};
        // The optimized projection calls directly into the local implementation.
        // Keep the default dictionary until this component is part of the runtime.
#if __has_include("runtime/XamlOptionalChanges/XamlOptionalChanges.mux.h")
        try
        {
            optimized = Settings::XamlOptionalChanges::IsChangeEnabled(Settings::XamlChangeId::DefaultStyleOptimizations);
        }
        catch (hresult_error const&) {}
#endif
        return winrt::Windows::Foundation::Uri(optimized ?
            L"ms-appx:///Microsoft.UI.Xaml/Themes/generic_perf2026.xaml" : L"ms-appx:///Microsoft.UI.Xaml/Themes/generic.xaml");
    }

    inline hstring bar_resource(hstring const& key, hstring const& fallback)
    {
        // Unpackaged hosts may run before the framework PRI is available.
        try
        {
            Microsoft::Windows::ApplicationModel::Resources::ResourceManager manager;
            if (auto map = manager.MainResourceMap().TryGetSubtree(L"Microsoft.UI.Xaml/Resources"))
                if (auto resource = map.TryGetValue(key)) return resource.ValueAsString();
        }
        catch (hresult_error const&) {}
        return fallback;
    }
}
