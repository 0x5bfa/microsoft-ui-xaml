// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ScalarTransition.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ScalarTransition : ScalarTransitionT<ScalarTransition>
    {
        using DurationType = winrt::Windows::Foundation::TimeSpan;
        DurationType Duration();
        void Duration(DurationType value);
        DurationType duration{ std::chrono::milliseconds(300) };
    };
}
