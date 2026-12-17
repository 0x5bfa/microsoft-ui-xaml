// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "BrushTransition.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct BrushTransition : BrushTransitionT<BrushTransition>
    {
        using DurationType = winrt::Windows::Foundation::TimeSpan;
        DurationType Duration();
        void Duration(DurationType value);
        DurationType duration{ std::chrono::milliseconds(150) };
    };
}
