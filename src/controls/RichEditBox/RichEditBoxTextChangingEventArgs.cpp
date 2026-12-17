// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.RichEditBoxTextChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    RichEditBoxTextChangingEventArgs::RichEditBoxTextChangingEventArgs(bool changing) : changing(changing) {}

    bool RichEditBoxTextChangingEventArgs::IsContentChanging() const { return changing; }
}
