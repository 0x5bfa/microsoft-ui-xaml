// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ButtonInteractionInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ButtonInteractionInvokedEventArgs : mux::runtime::Tracked<ButtonInteractionInvokedEventArgs, ButtonInteractionInvokedEventArgsT<ButtonInteractionInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        ButtonInteractionInvokedEventArgs() = default;
        explicit ButtonInteractionInvokedEventArgs(UI::Xaml::UIElement const& value) { target.set(value); }
        UI::Xaml::UIElement Target() { return target.get(); }
        mux::runtime::tracker_ref<UI::Xaml::UIElement> target{ tracking };
    };
}
