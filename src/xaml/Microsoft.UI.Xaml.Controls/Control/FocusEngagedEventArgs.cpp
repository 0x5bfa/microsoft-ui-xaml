// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.FocusEngagedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool FocusEngagedEventArgs::Handled() { return handled; }

    void FocusEngagedEventArgs::Handled(bool value) { handled = value; }
}
