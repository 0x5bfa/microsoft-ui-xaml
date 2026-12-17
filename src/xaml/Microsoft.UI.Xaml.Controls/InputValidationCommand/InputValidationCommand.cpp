// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INPUTVALIDATION)
    void InputValidationCommand::update(Target const& target) const
    {
        if (auto control = target.try_as<Controls::Control>()) validation::present(*get_self<Control>(control));
    }
#else
#include "Controls.InputValidationCommand.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InputValidationCommand::Mode InputValidationCommand::InputValidationMode() const { tracking.check_thread(); return mode; }

    InputValidationCommand::Kind InputValidationCommand::InputValidationKind() const { tracking.check_thread(); return kind; }

    void InputValidationCommand::InputValidationMode(Mode value)
    {
            tracking.check_thread();
            if (std::exchange(mode, value) != value) refresh();
        }

    void InputValidationCommand::InputValidationKind(Kind value)
    {
            tracking.check_thread();
            if (std::exchange(kind, value) != value) refresh();
        }

    bool InputValidationCommand::CanValidate(Target const& target)
    {
            check(target);
            return overridable().CanValidateCore(target);
        }

    void InputValidationCommand::Validate(Target const& target)
    {
            check(target);
            overridable().ValidateCore(target);
        }

    bool InputValidationCommand::CanValidateCore(Target const& target)
    {
            check(target);
            // Continuous validation starts after the first error. Only Auto
            // defers the decision to the control's own validation mode.
            return target.HasValidationErrors() && (mode != Mode::Auto || target.InputValidationMode() != Mode::Disabled);
        }

    void InputValidationCommand::ValidateCore(Target const& target)
    {
            // The base command supplies no application-specific validation
            // rule. Derived commands populate ValidationErrors in this override.
            check(target);
        }

    void InputValidationCommand::attach(Target const& target)
    {
            check(target);
            detach(target);
            targets.emplace_back(target);
            update(target);
        }

    void InputValidationCommand::detach(Target const& target)
    {
            tracking.check_thread();
            std::erase_if(targets, [&](auto const& weak)
            {
                auto current = weak.get();
                return !current || current == target;
            });
        }

    void InputValidationCommand::check(Target const& target) const
    {
            tracking.check_thread();
            if (!target) throw hresult_invalid_argument();
        }

    void InputValidationCommand::refresh()
    {
            auto command = get_strong().as<Controls::InputValidationCommand>();
            auto snapshot = targets;
            for (auto const& weak : snapshot)
                if (auto current = weak.get())
                    if (auto source = current.try_as<Controls::IInputValidationControl2>(); source && source.ValidationCommand() == command)
                        update(current);
            std::erase_if(targets, [](auto const& weak) { return !weak.get(); });
        }
}
#endif
