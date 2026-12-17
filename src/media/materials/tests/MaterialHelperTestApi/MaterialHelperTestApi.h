// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.MaterialHelperTestApi.mux.g.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct MaterialHelperTestApi : generated::MaterialHelperTestApiT<MaterialHelperTestApi>
    {
        static bool SimulateDisabledByPolicy();
        static void SimulateDisabledByPolicy(bool);
        static bool IgnoreAreEffectsFast();
        static void IgnoreAreEffectsFast(bool);
    };
}
