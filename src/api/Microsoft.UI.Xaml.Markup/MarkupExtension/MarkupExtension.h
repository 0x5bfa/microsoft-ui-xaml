// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Markup.MarkupExtension.g.h"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    struct MarkupExtension : mux::runtime::Tracked<MarkupExtension,
        MarkupExtensionT<MarkupExtension, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        IInspectable ProvideValue() { return nullptr; }

        // Extensions written before IXamlServiceProvider override only the parameterless method.
        IInspectable ProvideValue(Xaml::IXamlServiceProvider const&) { return overridable().ProvideValue(); }
    };
}
