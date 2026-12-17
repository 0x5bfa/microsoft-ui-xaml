// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SelectTemplateEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SelectTemplateEventArgs : mux::runtime::Tracked<SelectTemplateEventArgs, SelectTemplateEventArgsT<SelectTemplateEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        SelectTemplateEventArgs(IInspectable const& data, Xaml::UIElement const& parent);
        IInspectable DataContext();
        Xaml::UIElement Owner();
        hstring TemplateKey();
        void TemplateKey(hstring const& value);
    private:
        hstring key;
        mux::runtime::tracker_ref<IInspectable> context{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> owner{ tracking };
    };
}
