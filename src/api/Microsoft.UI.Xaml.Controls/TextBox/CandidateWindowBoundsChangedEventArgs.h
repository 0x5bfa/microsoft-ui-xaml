// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CandidateWindowBoundsChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CandidateWindowBoundsChangedEventArgs : CandidateWindowBoundsChangedEventArgsT<CandidateWindowBoundsChangedEventArgs>
    {
        explicit CandidateWindowBoundsChangedEventArgs(winrt::Windows::Foundation::Rect const& bounds) : bounds(bounds) {}
        winrt::Windows::Foundation::Rect Bounds() const { return bounds; }
    private:
        winrt::Windows::Foundation::Rect const bounds;
    };
}
