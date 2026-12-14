// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkStrokesCollectedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Snapshot of the InkStroke objects handed to InkPresenter.StrokesCollected. InkStroke is
    // agile, so the strokes are copied on the ink thread and this args object is re-raised on
    // the UI thread.
    struct InkStrokesCollectedEventArgs : InkStrokesCollectedEventArgsT<InkStrokesCollectedEventArgs>
    {
        InkStrokesCollectedEventArgs(winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> const& strokes)
            : m_strokes(strokes) {}

        winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> Strokes() const noexcept { return m_strokes; }

    private:
        winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> m_strokes{ nullptr };
    };
}
