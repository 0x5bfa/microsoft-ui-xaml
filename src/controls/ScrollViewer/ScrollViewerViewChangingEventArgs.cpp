// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollViewerViewChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollViewerViewChangingEventArgs::ScrollViewerViewChangingEventArgs(Controls::ScrollViewerView const& step,
            Controls::ScrollViewerView const& target, bool inertia) : next(step), finalView(target), inertial(inertia) {}

    Controls::ScrollViewerView ScrollViewerViewChangingEventArgs::NextView() { return next; }

    Controls::ScrollViewerView ScrollViewerViewChangingEventArgs::FinalView() { return finalView; }

    bool ScrollViewerViewChangingEventArgs::IsInertial() { return inertial; }
}
