// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollViewerViewChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollViewerViewChangedEventArgs::ScrollViewerViewChangedEventArgs(bool value ) : intermediate(value) {}

    bool ScrollViewerViewChangedEventArgs::IsIntermediate() { return intermediate; }
}
