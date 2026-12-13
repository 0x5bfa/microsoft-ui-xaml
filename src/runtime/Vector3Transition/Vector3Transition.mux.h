// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Vector3Transition.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct Vector3Transition : Vector3TransitionT<Vector3Transition>
    {
        using DurationType = winrt::Windows::Foundation::TimeSpan;
        DurationType Duration() { return duration; }
        void Duration(DurationType value)
        {
            if (value.count() < 0) throw hresult_invalid_argument();
            duration = value;
        }
        DurationType duration{ std::chrono::milliseconds(167) };
        Xaml::Vector3TransitionComponents Components() { return components; }
        void Components(Xaml::Vector3TransitionComponents value) { components = value; }
        Xaml::Vector3TransitionComponents components{ Xaml::Vector3TransitionComponents(7) };
    };
}
