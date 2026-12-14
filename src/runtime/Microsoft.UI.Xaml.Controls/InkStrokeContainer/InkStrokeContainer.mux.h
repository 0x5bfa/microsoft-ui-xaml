// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkStrokeContainer.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Manipulable subset of Windows.UI.Input.Inking.InkStrokeContainer. The OS container is
    // thread-affine (does not QI IAgileObject), so each operation marshals to the ink thread
    // through the owning InkPresenter proxy. InkStroke is agile, so strokes returned by GetStrokes()
    // are safe to hand back to the caller.
    struct InkStrokeContainer : InkStrokeContainerT<InkStrokeContainer>
    {
        InkStrokeContainer(muxc::InkPresenter const& owner);

        void Clear();
        winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> GetStrokes();
        void AddStroke(inking::InkStroke const& stroke);
        void AddStrokes(winrt::Windows::Foundation::Collections::IIterable<inking::InkStroke> const& strokes);
        winrt::Windows::Foundation::IAsyncAction SaveAsync(winrt::Windows::Storage::Streams::IOutputStream outputStream);
        winrt::Windows::Foundation::IAsyncAction SaveAsync(winrt::Windows::Storage::Streams::IOutputStream outputStream, inking::InkPersistenceFormat inkPersistenceFormat);
        winrt::Windows::Foundation::IAsyncAction LoadAsync(winrt::Windows::Storage::Streams::IInputStream inputStream);
        inking::InkStroke GetStrokeById(uint32_t id);
        winrt::Windows::Foundation::Rect DeleteSelected();
        winrt::Windows::Foundation::Rect MoveSelected(winrt::Windows::Foundation::Point const& translation);
        winrt::Windows::Foundation::Rect SelectWithLine(winrt::Windows::Foundation::Point const& from, winrt::Windows::Foundation::Point const& to);
        winrt::Windows::Foundation::Rect SelectWithPolyLine(winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::Point> const& points);
        winrt::Windows::Foundation::Rect BoundingRect();
        void CopySelectedToClipboard();
        winrt::Windows::Foundation::Rect PasteFromClipboard(winrt::Windows::Foundation::Point const& position);
        bool CanPasteFromClipboard();

    private:
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };
    };
}
