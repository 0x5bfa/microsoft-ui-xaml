// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkUnprocessedInput.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Mirror of Windows.UI.Input.Inking.InkUnprocessedInput. Same marshaling model as InkStrokeInput.
    struct InkUnprocessedInput : InkUnprocessedInputT<InkUnprocessedInput>
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<muxc::InkUnprocessedInput, winrt::Windows::UI::Core::PointerEventArgs>;

        winrt::event_token PointerEntered(Handler const& h) { return m_pointerEntered.add(h); }
        void PointerEntered(winrt::event_token const& t) noexcept { m_pointerEntered.remove(t); }
        winrt::event_token PointerHovered(Handler const& h) { return m_pointerHovered.add(h); }
        void PointerHovered(winrt::event_token const& t) noexcept { m_pointerHovered.remove(t); }
        winrt::event_token PointerExited(Handler const& h) { return m_pointerExited.add(h); }
        void PointerExited(winrt::event_token const& t) noexcept { m_pointerExited.remove(t); }
        winrt::event_token PointerPressed(Handler const& h) { return m_pointerPressed.add(h); }
        void PointerPressed(winrt::event_token const& t) noexcept { m_pointerPressed.remove(t); }
        winrt::event_token PointerMoved(Handler const& h) { return m_pointerMoved.add(h); }
        void PointerMoved(winrt::event_token const& t) noexcept { m_pointerMoved.remove(t); }
        winrt::event_token PointerReleased(Handler const& h) { return m_pointerReleased.add(h); }
        void PointerReleased(winrt::event_token const& t) noexcept { m_pointerReleased.remove(t); }
        winrt::event_token PointerLost(Handler const& h) { return m_pointerLost.add(h); }
        void PointerLost(winrt::event_token const& t) noexcept { m_pointerLost.remove(t); }

        // Internal (not on the winmd surface): raise helpers called by the InkPresenter proxy.
        void RaisePointerEntered(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerEntered(*this, a); }
        void RaisePointerHovered(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerHovered(*this, a); }
        void RaisePointerExited(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerExited(*this, a); }
        void RaisePointerPressed(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerPressed(*this, a); }
        void RaisePointerMoved(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerMoved(*this, a); }
        void RaisePointerReleased(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerReleased(*this, a); }
        void RaisePointerLost(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerLost(*this, a); }

        // Internal: whether the app has a handler for an event. Checked on the ink thread before an event is copied, so an
        // event nobody listens to costs nothing. Reads an atomic flag (InkTrackedEvent); an add or remove that races with it
        // decides only that one event.
        bool HasPointerEntered() const noexcept { return m_pointerEntered.HasHandlers(); }
        bool HasPointerHovered() const noexcept { return m_pointerHovered.HasHandlers(); }
        bool HasPointerExited() const noexcept { return m_pointerExited.HasHandlers(); }
        bool HasPointerPressed() const noexcept { return m_pointerPressed.HasHandlers(); }
        bool HasPointerMoved() const noexcept { return m_pointerMoved.HasHandlers(); }
        bool HasPointerReleased() const noexcept { return m_pointerReleased.HasHandlers(); }
        bool HasPointerLost() const noexcept { return m_pointerLost.HasHandlers(); }

        // Back-pointer to the owning presenter mirror (UWP parity). Weak, so it never keeps the owner
        // alive; returns null once the owner is gone. Set by InkPresenter::Start (post-construction).
        muxc::InkPresenter InkPresenter() { return m_owner.get(); }
        void SetOwner(winrt::weak_ref<muxc::InkPresenter> const& owner) { m_owner = owner; }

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
