// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationContext.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationContext : mux::runtime::Tracked<InputValidationContext,
        InputValidationContextT<InputValidationContext, Data::ICustomPropertyProvider, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        InputValidationContext(hstring const& memberName, bool isRequired) : name(memberName), required(isRequired) {}
        hstring MemberName() const { tracking.check_thread(); return name; }
        bool IsInputRequired() const { tracking.check_thread(); return required; }

        mux::runtime::TypeName Type() const
        {
            return { L"Microsoft.UI.Xaml.Controls.InputValidationContext", winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
        }
        Data::ICustomProperty GetCustomProperty(hstring const&);
        Data::ICustomProperty GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }
        hstring GetStringRepresentation() const { return MemberName(); }
    private:
        hstring const name;
        bool const required;
    };
}
