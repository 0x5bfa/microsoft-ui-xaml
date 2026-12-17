// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnnotatedScrollBarScrollingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnnotatedScrollBarScrollingEventArgs : AnnotatedScrollBarScrollingEventArgsT<AnnotatedScrollBarScrollingEventArgs>
    {
        AnnotatedScrollBarScrollingEventArgs(double offset, AnnotatedScrollBarScrollingEventKind eventKind);
        double ScrollOffset();
        AnnotatedScrollBarScrollingEventKind ScrollingEventKind();
        bool Cancel();
        void Cancel(bool value);

    private:
        double position;
        AnnotatedScrollBarScrollingEventKind kind;
        bool canceled{};
    };
}
