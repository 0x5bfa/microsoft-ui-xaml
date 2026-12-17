// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.AnnotatedScrollBarScrollingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AnnotatedScrollBarScrollingEventArgs::AnnotatedScrollBarScrollingEventArgs(double offset, AnnotatedScrollBarScrollingEventKind eventKind) :
            position(offset), kind(eventKind) {}

    double AnnotatedScrollBarScrollingEventArgs::ScrollOffset() { return position; }

    AnnotatedScrollBarScrollingEventKind AnnotatedScrollBarScrollingEventArgs::ScrollingEventKind() { return kind; }

    bool AnnotatedScrollBarScrollingEventArgs::Cancel() { return canceled; }

    void AnnotatedScrollBarScrollingEventArgs::Cancel(bool value) { canceled = value; }
}
