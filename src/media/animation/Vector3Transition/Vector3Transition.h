// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Vector3Transition.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct Vector3Transition : Vector3TransitionT<Vector3Transition>
    {
        using DurationType = winrt::Windows::Foundation::TimeSpan;
        DurationType Duration();
        void Duration(DurationType value);
        DurationType duration{ std::chrono::milliseconds(300) };
        Xaml::Vector3TransitionComponents Components();
        void Components(Xaml::Vector3TransitionComponents value);
        Xaml::Vector3TransitionComponents components{ Xaml::Vector3TransitionComponents(7) };
    };
}
