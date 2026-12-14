// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once


#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::validation
{
    using Target = Controls::IInputValidationControl;
    using Command = Controls::InputValidationCommand;
    using Context = Controls::InputValidationContext;
    using Error = Controls::InputValidationError;
    using Mode = Controls::InputValidationMode;
    using Kind = Controls::InputValidationKind;
    using Object = mux::runtime::Object;
    using Property = mux::runtime::Property;
    using Errors = winrt::Windows::Foundation::Collections::IObservableVector<Error>;
    using Objects = winrt::Windows::Foundation::Collections::IObservableVector<Object>;
    using HasHandler = winrt::Windows::Foundation::TypedEventHandler<Target, Controls::HasValidationErrorsChangedEventArgs>;
    using ErrorHandler = winrt::Windows::Foundation::TypedEventHandler<Target, Controls::InputValidationErrorEventArgs>;
    inline constexpr auto hasEvent = L"Microsoft.UI.Xaml.Controls.IInputValidationControl.HasValidationErrorsChanged";
    inline constexpr auto errorEvent = L"Microsoft.UI.Xaml.Controls.IInputValidationControl.ValidationError";

    Errors create_errors(Control& owner, Property const& collection, Property const& flag);
    void command_changed(Control& owner, Object const& old, Object const& next);
    void present(Control& owner);
    void settings_changed(Control& owner);
    void sync_editor(Control& owner, bool detach);

    // The private interfaces are implemented by individual input controls.
    // The original XBF tables assign the seven properties consecutive IDs.
    // RichEditBox has no current stable IDs for these members.
    template<class T, class Base, uint16_t ownerId, uint16_t firstId>
    struct InputControl : Base
    {
        using ValidationBase = InputControl;

    private:
        template<class V>
        static constexpr Property validation_descriptor(std::wstring_view name, uint16_t offset, bool writable = true)
        {
            return { winrt::name_of<T>(), name, ownerId, uint16_t(firstId ? firstId + offset : 0),
                true, false, writable, &mux::runtime::default_value<V>, &mux::runtime::values_equal<V>,
                &mux::runtime::validate_value<V>, &mux::runtime::applies_to<T>, nullptr };
        }
        template<class V> V read_validation(Property const& key)
        {
            return mux::runtime::read<V>(this->GetValue(mux::runtime::property(key)));
        }
        template<class V> void write_validation(Property const& key, V const& value)
        {
            this->SetValue(mux::runtime::property(key), mux::runtime::box(value));
        }

        std::unique_ptr<mux::runtime::tracker_ref<Errors>> errors;
        bool validating{};

    public:
        inline static constexpr auto ErrorTemplateDescriptor = validation_descriptor<Xaml::DataTemplate>(L"ErrorTemplate", 0);
        inline static constexpr auto HasValidationErrorsDescriptor = validation_descriptor<bool>(L"HasValidationErrors", 1, false);
        inline static constexpr auto InputValidationKindDescriptor = validation_descriptor<Kind>(L"InputValidationKind", 2);
        inline static constexpr auto InputValidationModeDescriptor = validation_descriptor<Mode>(L"InputValidationMode", 3);
        inline static constexpr auto ValidationCommandDescriptor = validation_descriptor<Command>(L"ValidationCommand", 4);
        inline static constexpr auto ValidationContextDescriptor = validation_descriptor<Context>(L"ValidationContext", 5);
        inline static constexpr auto ValidationErrorsDescriptor = validation_descriptor<Objects>(L"ValidationErrors", 6, false);

        Errors ValidationErrors()
        {
            this->tracking.check_thread();
            if (!errors)
            {
                auto slot = std::make_unique<mux::runtime::tracker_ref<Errors>>(this->tracking);
                slot->set(create_errors(*this, ValidationErrorsDescriptor, HasValidationErrorsDescriptor));
                errors = std::move(slot);
            }
            return errors->get();
        }
        bool HasValidationErrors() { return read_validation<bool>(HasValidationErrorsDescriptor); }
        Context ValidationContext() { return read_validation<Context>(ValidationContextDescriptor); }
        void ValidationContext(Context const& value) { write_validation(ValidationContextDescriptor, value); }
        Xaml::DataTemplate ErrorTemplate() { return read_validation<Xaml::DataTemplate>(ErrorTemplateDescriptor); }
        void ErrorTemplate(Xaml::DataTemplate const& value) { write_validation(ErrorTemplateDescriptor, value); }
        Mode InputValidationMode() { return read_validation<Mode>(InputValidationModeDescriptor); }
        void InputValidationMode(Mode value) { write_validation(InputValidationModeDescriptor, value); }
        Kind InputValidationKind() { return read_validation<Kind>(InputValidationKindDescriptor); }
        void InputValidationKind(Kind value) { write_validation(InputValidationKindDescriptor, value); }
        Command ValidationCommand() { return read_validation<Command>(ValidationCommandDescriptor); }
        void ValidationCommand(Command const& value) { write_validation(ValidationCommandDescriptor, value); }
        event_token HasValidationErrorsChanged(HasHandler const& value) { return this->AddEvent(hasEvent, value); }
        void HasValidationErrorsChanged(event_token token) noexcept { this->RemoveEvent(hasEvent, token); }
        event_token ValidationError(ErrorHandler const& value) { return this->AddEvent(errorEvent, value); }
        void ValidationError(event_token token) noexcept { this->RemoveEvent(errorEvent, token); }

        Object initial(Property const& key) override
        {
            if (&key != &ValidationErrorsDescriptor) return Base::initial(key);
            // The typed collection owns the storage. XAML observes its object
            // projection, installed as an inherited value by create_errors().
            ValidationErrors();
            return this->GetValue(mux::runtime::property(key));
        }

        void replaced(Property const& key, Object const& old, Object const& next) override
        {
            if constexpr (std::is_same_v<T, Controls::AutoSuggestBox> || std::is_same_v<T, Controls::ComboBox>)
                if (&key == &Base::TemplateDescriptor) validation::sync_editor(*this, true);
            Base::replaced(key, old, next);
            if (&key == &ValidationCommandDescriptor) command_changed(*this, old, next);
            else if (&key == &ValidationContextDescriptor || key.name == L"Header" || key.name == L"HeaderTemplate" ||
                key.name == L"HeaderPlacement" || key.name == L"IsEditable") settings_changed(*this);
            else if (&key == &ErrorTemplateDescriptor || &key == &InputValidationModeDescriptor ||
                &key == &InputValidationKindDescriptor) present(*this);
        }

        void validate_input()
        {
            if (validating) return;
            auto command = ValidationCommand();
            if (!command) return;
            validating = true;
            struct Reset { bool& value; ~Reset() { value = false; } } reset{ validating };
            auto target = this->self().template as<Target>();
            if (command.CanValidate(target) && ValidationCommand() == command) command.Validate(target);
        }
    };
}
