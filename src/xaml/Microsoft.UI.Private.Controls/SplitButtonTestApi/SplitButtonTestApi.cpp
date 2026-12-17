// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.SplitButtonTestApi.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    bool SplitButtonTestApi::SimulateTouch() { return simulateTouch; }

    void SplitButtonTestApi::SimulateTouch(bool value) { simulateTouch = value; }
}
