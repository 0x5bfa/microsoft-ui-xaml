// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollViewerViewChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollViewerViewChangingEventArgs : ScrollViewerViewChangingEventArgsT<ScrollViewerViewChangingEventArgs>
    {
        ScrollViewerViewChangingEventArgs(Controls::ScrollViewerView const& step,
            Controls::ScrollViewerView const& target, bool inertia);
        Controls::ScrollViewerView NextView();
        Controls::ScrollViewerView FinalView();
        bool IsInertial();

    private:
        Controls::ScrollViewerView next, finalView;
        bool inertial;
    };
}
