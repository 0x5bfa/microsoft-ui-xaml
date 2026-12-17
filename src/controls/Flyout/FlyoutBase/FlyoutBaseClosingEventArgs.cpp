// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.FlyoutBaseClosingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    bool FlyoutBaseClosingEventArgs::Cancel() const { return cancel; }

    void FlyoutBaseClosingEventArgs::Cancel(bool value) { cancel = value; }
}
