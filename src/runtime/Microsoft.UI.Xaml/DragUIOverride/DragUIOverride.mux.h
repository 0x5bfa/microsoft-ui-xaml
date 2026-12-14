// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DragUIOverride.g.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragTypes.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DragUIOverride : mux::runtime::drag::VisualContent<mux::runtime::Tracked<DragUIOverride, DragUIOverrideT<DragUIOverride, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>, UI::Input::DragDrop::DragUIOverride>
    {
        hstring Caption() { return content.Caption(); }
        void Caption(hstring const& value) { content.Caption(value); }
        void Clear() { content.Clear(); }
        bool IsContentVisible() { return content.IsContentVisible(); }
        void IsContentVisible(bool value) { content.IsContentVisible(value); }
        bool IsCaptionVisible() { return content.IsCaptionVisible(); }
        void IsCaptionVisible(bool value) { content.IsCaptionVisible(value); }
        bool IsGlyphVisible() { return content.IsGlyphVisible(); }
        void IsGlyphVisible(bool value) { content.IsGlyphVisible(value); }
    };
}
