// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TeachingTipClosedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TeachingTipClosedEventArgs : TeachingTipClosedEventArgsT<TeachingTipClosedEventArgs>
    {
        explicit TeachingTipClosedEventArgs(TeachingTipCloseReason reason);
        TeachingTipCloseReason Reason() const noexcept;

    private:
        TeachingTipCloseReason const m_reason;
    };
}
