// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SemanticZoomLocation.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SemanticZoomLocation : mux::runtime::Tracked<SemanticZoomLocation,
        SemanticZoomLocationT<SemanticZoomLocation, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        IInspectable Item() { return item.get(); }
        void Item(IInspectable const& value) { item.set(value); }
        Rect Bounds() { return bounds; }
        void Bounds(Rect const& value) { bounds = value; }

    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        Rect bounds{};
    };
}
