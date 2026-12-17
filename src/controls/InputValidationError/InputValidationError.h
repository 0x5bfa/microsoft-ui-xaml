// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationError.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationError : mux::runtime::Tracked<InputValidationError,
        InputValidationErrorT<InputValidationError, Data::ICustomPropertyProvider, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit InputValidationError(hstring const& errorMessage);
        hstring ErrorMessage() const;

        mux::runtime::TypeName Type() const;
        Data::ICustomProperty GetCustomProperty(hstring const&);
        Data::ICustomProperty GetIndexedProperty(hstring const&, mux::runtime::TypeName const&);
        hstring GetStringRepresentation() const;
    private:
        hstring const message;
    };
}
