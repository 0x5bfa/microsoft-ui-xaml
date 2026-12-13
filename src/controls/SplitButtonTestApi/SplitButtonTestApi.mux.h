// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.SplitButtonTestApi.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct SplitButtonTestApi : SplitButtonTestApiT<SplitButtonTestApi>
    {
        static bool SimulateTouch() { return simulateTouch; }
        static void SimulateTouch(bool value) { simulateTouch = value; }

    private:
        inline static thread_local bool simulateTouch{};
    };
}
