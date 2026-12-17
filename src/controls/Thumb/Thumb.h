// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.Thumb.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct Thumb : generated::ThumbT<Thumb>
    {
        Thumb();
        Peer OnCreateAutomationPeer() override;
        void CancelDrag();
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerMoved(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool live) override;
        void update_state(bool) override;

    private:
        void finish(bool canceled);
        using Point = winrt::Windows::Foundation::Point;
        Point position(Input::PointerRoutedEventArgs const&);
        mux::runtime::Affine m_toParent{ mux::runtime::Affine::Identity() };
        Point m_origin{}, m_previous{};
        std::optional<uint32_t> m_pointerId;
        std::optional<Input::ManipulationModes> m_prePenMode;
        bool m_over{};
    };
}
