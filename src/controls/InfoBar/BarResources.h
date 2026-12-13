// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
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
