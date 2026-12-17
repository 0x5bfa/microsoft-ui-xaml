// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MapElementsLayer.mux.g.h"
#include "MapVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MapElementsLayer : generated::MapElementsLayerT<MapElementsLayer>
    {
        MapElementsLayer();

        void raise_click(Controls::MapElementClickEventArgs const& args);
    };
}
