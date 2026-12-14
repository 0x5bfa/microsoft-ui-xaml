// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/SnapPointBase/SnapPointBase.mux.h"
#include "Controls.Primitives.ScrollSnapPointBase.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollSnapPointBase : ScrollSnapPointBaseT<ScrollSnapPointBase, SnapPointBase>
    {
        ScrollSnapPointsAlignment Alignment() { return alignment; }

    protected:
        ScrollSnapPointsAlignment alignment{ ScrollSnapPointsAlignment::Near };
    };
}
