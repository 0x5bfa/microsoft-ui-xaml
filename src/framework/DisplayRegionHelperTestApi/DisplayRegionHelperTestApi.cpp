// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.DisplayRegionHelperTestApi.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    bool DisplayRegionHelperTestApi::SimulateDisplayRegions() { return simulate; }

    void DisplayRegionHelperTestApi::SimulateDisplayRegions(bool value) { simulate = value; }

    DisplayRegionHelperTestApi::Mode DisplayRegionHelperTestApi::SimulateMode() { return mode; }

    void DisplayRegionHelperTestApi::SimulateMode(Mode const& value) { mode = value; }
}
