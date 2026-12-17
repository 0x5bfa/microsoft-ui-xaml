// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DragUIOverride.g.h"
#include "xaml/Microsoft.UI.Xaml/DragUI/DragTypes.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DragUIOverride : mux::runtime::drag::VisualContent<mux::runtime::Tracked<DragUIOverride, DragUIOverrideT<DragUIOverride, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>, UI::Input::DragDrop::DragUIOverride>
    {
        hstring Caption();
        void Caption(hstring const& value);
        void Clear();
        bool IsContentVisible();
        void IsContentVisible(bool value);
        bool IsCaptionVisible();
        void IsCaptionVisible(bool value);
        bool IsGlyphVisible();
        void IsGlyphVisible(bool value);
    };
}
