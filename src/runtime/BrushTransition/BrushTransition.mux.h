// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "BrushTransition.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct BrushTransition : BrushTransitionT<BrushTransition>
    {
        using DurationType = winrt::Windows::Foundation::TimeSpan;
        DurationType Duration() { return duration; }
        void Duration(DurationType value)
        {
            if (value.count() < 0) throw hresult_invalid_argument();
            duration = value;
        }
        DurationType duration{ std::chrono::milliseconds(167) };
    };
}
