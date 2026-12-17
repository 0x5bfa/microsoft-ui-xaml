// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DropCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    mux::runtime::drag::Result DropCompletedEventArgs::DropResult() { return result; }
}
