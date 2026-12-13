// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.GeneratorPositionHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct GeneratorPositionHelper : GeneratorPositionHelperT<GeneratorPositionHelper>
    {
        static Primitives::GeneratorPosition FromIndexAndOffset(int32_t index, int32_t offset)
        {
            return { index, offset };
        }
    };
}
