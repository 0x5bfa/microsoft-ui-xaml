// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.XamlControlsResources.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Settings/XamlOptionalChanges/XamlOptionalChanges.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct XamlControlsResources : generated::XamlControlsResourcesT<XamlControlsResources>
    {
        XamlControlsResources() { load(false); }

        static void EnsureRevealLights(Xaml::UIElement const&) {}

        void replaced(Property const& key, Object const&, Object const& next) override
        {
            if (&key != &UseCompactResourcesDescriptor) return;
            auto compact = unbox_value<bool>(next);
#ifndef MUX_PRERELEASE
            // The shipped property callback runs after the new DP value is visible.
            if (compact) throw hresult_invalid_argument(
                L"XamlControlsResources.UseCompactResources property is only supported in Experimental releases of WinUI");
#endif
            load(compact);
        }

    private:
        void load(bool compact)
        {
            auto file = L"themeresources.xaml";
            if (compact) file = L"compact_themeresources.xaml";
            else if (Settings::implementation::XamlOptionalChanges::IsChangeEnabled(Settings::XamlChangeId::DefaultStyleOptimizations))
                file = L"themeresources_perf2026.xaml";
            Source(Uri(hstring(L"ms-appx:///Microsoft.UI.Xaml/Themes/") + file));
        }
    };
}
