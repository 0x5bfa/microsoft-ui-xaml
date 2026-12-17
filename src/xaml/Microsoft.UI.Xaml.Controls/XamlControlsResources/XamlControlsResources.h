// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.XamlControlsResources.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Settings/XamlOptionalChanges/XamlOptionalChanges.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct XamlControlsResources : generated::XamlControlsResourcesT<XamlControlsResources>
    {
        XamlControlsResources();

        static void EnsureRevealLights(Xaml::UIElement const&);

        void replaced(Property const& key, Object const&, Object const& next) override;

    private:
        void load(bool compact);
    };
}
