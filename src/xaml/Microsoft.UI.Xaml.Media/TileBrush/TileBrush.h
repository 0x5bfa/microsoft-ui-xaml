// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.TileBrush.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Media/Transform/Transform.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct TileBrush : generated::TileBrushT<TileBrush>
    {
        static Media::AlignmentX DefaultAlignmentX();
        static Media::AlignmentY DefaultAlignmentY();
        static Media::Stretch DefaultStretch();

        // Coordinates are local to the fill, including the absolute brush transform.
        mux::runtime::Affine mapping(float width, float height, float sourceWidth, float sourceHeight);
    };
}
