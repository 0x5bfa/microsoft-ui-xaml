// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationCommand.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationCommand : mux::runtime::Tracked<InputValidationCommand,
        InputValidationCommandT<InputValidationCommand, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Mode = Controls::InputValidationMode;
        using Kind = Controls::InputValidationKind;
        using Target = Controls::IInputValidationControl;

        Mode InputValidationMode() const;
        Kind InputValidationKind() const;
        void InputValidationMode(Mode value);
        void InputValidationKind(Kind value);

        bool CanValidate(Target const& target);
        void Validate(Target const& target);

        bool CanValidateCore(Target const& target);

        void ValidateCore(Target const& target);

        // A command may be shared by multiple controls. Keep its listeners
        // weak and recheck the binding after reentrant visual-state changes.
        void attach(Target const& target);

        void detach(Target const& target);

        void update(Target const& target) const;

    private:
        void check(Target const& target) const;

        void refresh();

        Mode mode{ Mode::Default };
        Kind kind{ Kind::Auto };
        std::vector<weak_ref<Target>> targets;
    };
}
