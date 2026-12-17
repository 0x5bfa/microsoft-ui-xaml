// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Vector3Transition.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Vector3Transition::DurationType Vector3Transition::Duration() { return duration; }

    void Vector3Transition::Duration(DurationType value)
    {
            if (value.count() < 0) throw hresult_invalid_argument();
            duration = value;
        }

    Xaml::Vector3TransitionComponents Vector3Transition::Components() { return components; }

    void Vector3Transition::Components(Xaml::Vector3TransitionComponents value) { components = value; }
}
