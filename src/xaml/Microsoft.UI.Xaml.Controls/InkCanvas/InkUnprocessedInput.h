// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkCanvas/InkInput.h"
#include "Controls.InkUnprocessedInput.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Mirror of Windows.UI.Input.Inking.InkUnprocessedInput. Same marshaling model as InkStrokeInput.
    struct InkUnprocessedInput : InkUnprocessedInputT<InkUnprocessedInput>
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<muxc::InkUnprocessedInput, winrt::Windows::UI::Core::PointerEventArgs>;

        winrt::event_token PointerEntered(Handler const& h);
        void PointerEntered(winrt::event_token const& t) noexcept;
        winrt::event_token PointerHovered(Handler const& h);
        void PointerHovered(winrt::event_token const& t) noexcept;
        winrt::event_token PointerExited(Handler const& h);
        void PointerExited(winrt::event_token const& t) noexcept;
        winrt::event_token PointerPressed(Handler const& h);
        void PointerPressed(winrt::event_token const& t) noexcept;
        winrt::event_token PointerMoved(Handler const& h);
        void PointerMoved(winrt::event_token const& t) noexcept;
        winrt::event_token PointerReleased(Handler const& h);
        void PointerReleased(winrt::event_token const& t) noexcept;
        winrt::event_token PointerLost(Handler const& h);
        void PointerLost(winrt::event_token const& t) noexcept;

        // Internal (not on the winmd surface): raise helpers called by the InkPresenter proxy.
        void RaisePointerEntered(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaisePointerHovered(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaisePointerExited(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaisePointerPressed(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaisePointerMoved(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaisePointerReleased(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaisePointerLost(winrt::Windows::UI::Core::PointerEventArgs const& a);

        // Internal: whether the app has a handler for an event. Checked on the ink thread before an event is copied, so an
        // event nobody listens to costs nothing. Reads an atomic flag (InkTrackedEvent); an add or remove that races with it
        // decides only that one event.
        bool HasPointerEntered() const noexcept;
        bool HasPointerHovered() const noexcept;
        bool HasPointerExited() const noexcept;
        bool HasPointerPressed() const noexcept;
        bool HasPointerMoved() const noexcept;
        bool HasPointerReleased() const noexcept;
        bool HasPointerLost() const noexcept;

        // Back-pointer to the owning presenter mirror (UWP parity). Weak, so it never keeps the owner
        // alive; returns null once the owner is gone. Set by InkPresenter::Start (post-construction).
        muxc::InkPresenter InkPresenter();
        void SetOwner(winrt::weak_ref<muxc::InkPresenter> const& owner);

    private:
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };
        InkTrackedEvent<Handler> m_pointerEntered;
        InkTrackedEvent<Handler> m_pointerHovered;
        InkTrackedEvent<Handler> m_pointerExited;
        InkTrackedEvent<Handler> m_pointerPressed;
        InkTrackedEvent<Handler> m_pointerMoved;
        InkTrackedEvent<Handler> m_pointerReleased;
        InkTrackedEvent<Handler> m_pointerLost;
    };
}
