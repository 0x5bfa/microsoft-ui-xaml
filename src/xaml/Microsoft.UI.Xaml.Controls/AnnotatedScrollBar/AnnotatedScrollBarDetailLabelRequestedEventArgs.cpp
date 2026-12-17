// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.AnnotatedScrollBarDetailLabelRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AnnotatedScrollBarDetailLabelRequestedEventArgs::AnnotatedScrollBarDetailLabelRequestedEventArgs(double offset) : position(offset) {}

    winrt::Windows::Foundation::IInspectable AnnotatedScrollBarDetailLabelRequestedEventArgs::Content() { return content.get(); }

    void AnnotatedScrollBarDetailLabelRequestedEventArgs::Content(IInspectable const& value) { content.set(value); }

    double AnnotatedScrollBarDetailLabelRequestedEventArgs::ScrollOffset() { return position; }
}
