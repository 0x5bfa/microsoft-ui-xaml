// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.CandidateWindowBoundsChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CandidateWindowBoundsChangedEventArgs::CandidateWindowBoundsChangedEventArgs(winrt::Windows::Foundation::Rect const& bounds) : bounds(bounds) {}

    winrt::Windows::Foundation::Rect CandidateWindowBoundsChangedEventArgs::Bounds() const { return bounds; }
}
