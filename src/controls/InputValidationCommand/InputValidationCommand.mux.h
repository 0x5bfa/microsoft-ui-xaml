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

        Mode InputValidationMode() const { tracking.check_thread(); return mode; }
        Kind InputValidationKind() const { tracking.check_thread(); return kind; }
        void InputValidationMode(Mode value)
        {
            tracking.check_thread();
            if (std::exchange(mode, value) != value) refresh();
        }
        void InputValidationKind(Kind value)
        {
            tracking.check_thread();
            if (std::exchange(kind, value) != value) refresh();
        }

        bool CanValidate(Target const& target)
        {
            check(target);
            return overridable().CanValidateCore(target);
        }
        void Validate(Target const& target)
        {
            check(target);
            overridable().ValidateCore(target);
        }

        bool CanValidateCore(Target const& target)
        {
            check(target);
            // Continuous validation starts after the first error. Only Auto
            // defers the decision to the control's own validation mode.
            return target.HasValidationErrors() && (mode != Mode::Auto || target.InputValidationMode() != Mode::Disabled);
        }

        void ValidateCore(Target const& target)
        {
            // The base command supplies no application-specific validation
            // rule. Derived commands populate ValidationErrors in this override.
            check(target);
        }

        // A command may be shared by multiple controls. Keep its listeners
        // weak and recheck the binding after reentrant visual-state changes.
        void attach(Target const& target)
        {
            check(target);
            detach(target);
            targets.emplace_back(target);
            update(target);
        }

        void detach(Target const& target)
        {
            tracking.check_thread();
            std::erase_if(targets, [&](auto const& weak)
            {
                auto current = weak.get();
                return !current || current == target;
            });
        }

        void update(Target const& target) const
        {
            auto control = target.try_as<Controls::Control>();
            if (!control) return;
            auto effectiveMode = mode == Mode::Default ? target.InputValidationMode() : mode;
            auto effectiveKind = kind == Kind::Auto ? target.InputValidationKind() : kind;
            if (effectiveMode == Mode::Disabled)
            {
                Xaml::VisualStateManager::GoToState(control, L"ValidationDisabled", false);
                return;
            }
            bool inlineErrors = effectiveKind == Kind::Inline;
            Xaml::VisualStateManager::GoToState(control, inlineErrors ? L"InlineValidationEnabled" : L"CompactValidationEnabled", false);
            Xaml::VisualStateManager::GoToState(control, !target.HasValidationErrors() ? L"ErrorsCleared" :
                inlineErrors ? L"InlineErrors" : L"CompactErrors", false);
        }

    private:
        void check(Target const& target) const
        {
            tracking.check_thread();
            if (!target) throw hresult_invalid_argument();
        }

        void refresh()
        {
            auto command = get_strong().as<Controls::InputValidationCommand>();
            auto snapshot = targets;
            for (auto const& weak : snapshot)
                if (auto current = weak.get())
                    if (auto source = current.try_as<Controls::IInputValidationControl2>(); source && source.ValidationCommand() == command)
                        update(current);
            std::erase_if(targets, [](auto const& weak) { return !weak.get(); });
        }

        Mode mode{ Mode::Default };
        Kind kind{ Kind::Auto };
        std::vector<weak_ref<Target>> targets;
    };
}
