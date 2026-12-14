// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkStrokesErasedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Snapshot of the InkStroke objects handed to InkPresenter.StrokesErased.
    struct InkStrokesErasedEventArgs : InkStrokesErasedEventArgsT<InkStrokesErasedEventArgs>
    {
        InkStrokesErasedEventArgs(winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> const& strokes)
            : m_strokes(strokes) {}

        winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> Strokes() const noexcept { return m_strokes; }

    private:
        winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> m_strokes{ nullptr };
    };
}
