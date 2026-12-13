// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationContext.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationContext : mux::runtime::Tracked<InputValidationContext,
        InputValidationContextT<InputValidationContext, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        InputValidationContext(hstring const& memberName, bool isRequired) : name(memberName), required(isRequired) {}
        hstring MemberName() const { tracking.check_thread(); return name; }
        bool IsInputRequired() const { tracking.check_thread(); return required; }
    private:
        hstring const name;
        bool const required;
    };
}
