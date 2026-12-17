// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationError.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationError : mux::runtime::Tracked<InputValidationError,
        InputValidationErrorT<InputValidationError, Data::ICustomPropertyProvider, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit InputValidationError(hstring const& errorMessage) : message(errorMessage) {}
        hstring ErrorMessage() const { tracking.check_thread(); return message; }

        mux::runtime::TypeName Type() const
        {
            return { L"Microsoft.UI.Xaml.Controls.InputValidationError", winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
        }
        Data::ICustomProperty GetCustomProperty(hstring const&);
        Data::ICustomProperty GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }
        hstring GetStringRepresentation() const { return ErrorMessage(); }
    private:
        hstring const message;
    };
}
