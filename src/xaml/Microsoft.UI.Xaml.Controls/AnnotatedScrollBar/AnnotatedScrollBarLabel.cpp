// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.AnnotatedScrollBarLabel.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AnnotatedScrollBarLabel::AnnotatedScrollBarLabel(IInspectable const& value, double offset) : position(offset) { content.set(value); }

    winrt::Windows::Foundation::IInspectable AnnotatedScrollBarLabel::Content() { return content.get(); }

    double AnnotatedScrollBarLabel::ScrollOffset() { return position; }
}
