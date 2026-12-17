// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.FlyoutShowOptions.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    FlyoutShowOptions::OptionalPoint FlyoutShowOptions::Position() { return position; }

    void FlyoutShowOptions::Position(OptionalPoint const& value) { position = value; }

    FlyoutShowOptions::OptionalRect FlyoutShowOptions::ExclusionRect() { return exclusion; }

    void FlyoutShowOptions::ExclusionRect(OptionalRect const& value) { exclusion = value; }

    FlyoutPlacementMode FlyoutShowOptions::Placement() { return placement; }

    void FlyoutShowOptions::Placement(FlyoutPlacementMode value) { placement = value; }

    FlyoutShowMode FlyoutShowOptions::ShowMode() { return mode; }

    void FlyoutShowOptions::ShowMode(FlyoutShowMode value) { mode = value; }
}
