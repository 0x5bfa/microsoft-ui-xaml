// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationContext.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationContext : mux::runtime::Tracked<InputValidationContext,
        InputValidationContextT<InputValidationContext, Data::ICustomPropertyProvider, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        InputValidationContext(hstring const& memberName, bool isRequired);
        hstring MemberName() const;
        bool IsInputRequired() const;

        mux::runtime::TypeName Type() const;
        Data::ICustomProperty GetCustomProperty(hstring const&);
        Data::ICustomProperty GetIndexedProperty(hstring const&, mux::runtime::TypeName const&);
        hstring GetStringRepresentation() const;
    private:
        hstring const name;
        bool const required;
    };
}
