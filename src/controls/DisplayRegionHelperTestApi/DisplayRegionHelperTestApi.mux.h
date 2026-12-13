// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.DisplayRegionHelperTestApi.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct DisplayRegionHelperTestApi : DisplayRegionHelperTestApiT<DisplayRegionHelperTestApi>
    {
        using Mode = Xaml::Controls::TwoPaneViewMode;
        static bool SimulateDisplayRegions() { return simulate; }
        static void SimulateDisplayRegions(bool value) { simulate = value; }
        static Mode SimulateMode() { return mode; }
        static void SimulateMode(Mode const& value) { mode = value; }

    private:
        inline static thread_local bool simulate{};
        inline static thread_local Mode mode{ Mode::SinglePane };
    };
}
