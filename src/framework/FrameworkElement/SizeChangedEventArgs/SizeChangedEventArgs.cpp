// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "SizeChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    SizeChangedEventArgs::SizeChangedEventArgs(Size before, Size after) : previous(before), next(after) {}

    SizeChangedEventArgs::Size SizeChangedEventArgs::PreviousSize() { return previous; }

    SizeChangedEventArgs::Size SizeChangedEventArgs::NewSize() { return next; }
}
