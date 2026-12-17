// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InkStrokesCollectedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkStrokesCollectedEventArgs::InkStrokesCollectedEventArgs(winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> const& strokes) : m_strokes(strokes) {}

    winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> InkStrokesCollectedEventArgs::Strokes() const noexcept { return m_strokes; }
}
