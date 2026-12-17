// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.PivotItemEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::PivotItem PivotItemEventArgs::Item() { return item.get(); }

    void PivotItemEventArgs::Item(Controls::PivotItem const& value) { item.set(value); }
}
