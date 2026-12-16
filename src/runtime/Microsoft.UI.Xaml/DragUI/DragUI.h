// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DragUI.g.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragTypes.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DragUI : mux::runtime::drag::VisualContent<mux::runtime::Tracked<DragUI, DragUIT<DragUI, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>, UI::Input::DragDrop::DragOperation>
    {
        void SetContentFromDataPackage()
        {
            content.DragUIContentMode(UI::Input::DragDrop::DragUIContentMode::Auto);
        }
    };
}
