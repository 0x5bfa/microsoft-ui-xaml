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
        OptionalPoint Position();
        void Position(OptionalPoint const& value);
        OptionalRect ExclusionRect();
        void ExclusionRect(OptionalRect const& value);
        FlyoutPlacementMode Placement();
        void Placement(FlyoutPlacementMode value);
        FlyoutShowMode ShowMode();
        void ShowMode(FlyoutShowMode value);
        OptionalPoint position{ nullptr };
        OptionalRect exclusion{ nullptr };
        FlyoutPlacementMode placement{ FlyoutPlacementMode::Auto };
        FlyoutShowMode mode{ FlyoutShowMode::Auto };
    };
}
