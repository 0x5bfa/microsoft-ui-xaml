// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.FlyoutShowOptions.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct FlyoutShowOptions : mux::runtime::Tracked<FlyoutShowOptions, FlyoutShowOptionsT<FlyoutShowOptions, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using OptionalPoint = winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::Point>;
        using OptionalRect = winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::Rect>;
        OptionalPoint Position() { return position; }
        void Position(OptionalPoint const& value) { position = value; }
        OptionalRect ExclusionRect() { return exclusion; }
        void ExclusionRect(OptionalRect const& value) { exclusion = value; }
        FlyoutPlacementMode Placement() { return placement; }
        void Placement(FlyoutPlacementMode value) { placement = value; }
        FlyoutShowMode ShowMode() { return mode; }
        void ShowMode(FlyoutShowMode value) { mode = value; }
        OptionalPoint position{ nullptr };
        OptionalRect exclusion{ nullptr };
        FlyoutPlacementMode placement{ FlyoutPlacementMode::Auto };
        FlyoutShowMode mode{ FlyoutShowMode::Auto };
    };
}
