// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TabularControlsResources.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TabularControlsResources : generated::TabularControlsResourcesT<TabularControlsResources>
    {
        TabularControlsResources()
        {
            Source(Uri(L"ms-appx:///Microsoft.UI.Xaml.Controls.Tabular/Themes/themeresources.xaml"));
        }
    };
}
