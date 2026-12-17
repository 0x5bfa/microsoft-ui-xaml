// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    template<class Base>
    struct FocusRoute : Base
    {
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        FocusNavigationDirection Direction() { return direction; }
        FocusInputDeviceKind InputDevice() { return device; }

        bool handled{};
        FocusNavigationDirection direction{ FocusNavigationDirection::None };
        FocusInputDeviceKind device{};
    };

    template<class Base>
    struct FocusRequest : FocusRoute<Base>
    {
        Xaml::DependencyObject OldFocusedElement() { return previous.get(); }
        Xaml::DependencyObject NewFocusedElement() { return next.get(); }
        void NewFocusedElement(Xaml::DependencyObject const& value)
        {
            if (!TrySetNewFocusedElement(value)) throw hresult_illegal_method_call();
        }
        Xaml::FocusState FocusState() { return state; }
        guid CorrelationId() { return correlation; }
        bool Cancel() { return canceled; }
        void Cancel(bool value)
        {
            if (!canChange) throw hresult_illegal_method_call();
            canceled = value;
        }
        bool TryCancel()
        {
            if (canChange) canceled = true;
            return canChange;
        }
        bool TrySetNewFocusedElement(Xaml::DependencyObject const& value)
        {
            if (!canChange || !value) return false;
            next.set(value);
            return true;
        }

        bool canChange{}, canceled{};
        Xaml::FocusState state{};
        guid correlation{};
        mux::runtime::tracker_ref<Xaml::DependencyObject> previous{ this->tracking }, next{ this->tracking };
    };
}
