// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InkUnprocessedInput.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::event_token InkUnprocessedInput::PointerEntered(Handler const& h) { return m_pointerEntered.add(h); }

    void InkUnprocessedInput::PointerEntered(winrt::event_token const& t) noexcept { m_pointerEntered.remove(t); }

    winrt::event_token InkUnprocessedInput::PointerHovered(Handler const& h) { return m_pointerHovered.add(h); }

    void InkUnprocessedInput::PointerHovered(winrt::event_token const& t) noexcept { m_pointerHovered.remove(t); }

    winrt::event_token InkUnprocessedInput::PointerExited(Handler const& h) { return m_pointerExited.add(h); }

    void InkUnprocessedInput::PointerExited(winrt::event_token const& t) noexcept { m_pointerExited.remove(t); }

    winrt::event_token InkUnprocessedInput::PointerPressed(Handler const& h) { return m_pointerPressed.add(h); }

    void InkUnprocessedInput::PointerPressed(winrt::event_token const& t) noexcept { m_pointerPressed.remove(t); }

    winrt::event_token InkUnprocessedInput::PointerMoved(Handler const& h) { return m_pointerMoved.add(h); }

    void InkUnprocessedInput::PointerMoved(winrt::event_token const& t) noexcept { m_pointerMoved.remove(t); }

    winrt::event_token InkUnprocessedInput::PointerReleased(Handler const& h) { return m_pointerReleased.add(h); }

    void InkUnprocessedInput::PointerReleased(winrt::event_token const& t) noexcept { m_pointerReleased.remove(t); }

    winrt::event_token InkUnprocessedInput::PointerLost(Handler const& h) { return m_pointerLost.add(h); }

    void InkUnprocessedInput::PointerLost(winrt::event_token const& t) noexcept { m_pointerLost.remove(t); }

    void InkUnprocessedInput::RaisePointerEntered(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerEntered(*this, a); }

    void InkUnprocessedInput::RaisePointerHovered(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerHovered(*this, a); }

    void InkUnprocessedInput::RaisePointerExited(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerExited(*this, a); }

    void InkUnprocessedInput::RaisePointerPressed(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerPressed(*this, a); }

    void InkUnprocessedInput::RaisePointerMoved(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerMoved(*this, a); }

    void InkUnprocessedInput::RaisePointerReleased(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerReleased(*this, a); }

    void InkUnprocessedInput::RaisePointerLost(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_pointerLost(*this, a); }

    bool InkUnprocessedInput::HasPointerEntered() const noexcept { return m_pointerEntered.HasHandlers(); }

    bool InkUnprocessedInput::HasPointerHovered() const noexcept { return m_pointerHovered.HasHandlers(); }

    bool InkUnprocessedInput::HasPointerExited() const noexcept { return m_pointerExited.HasHandlers(); }

    bool InkUnprocessedInput::HasPointerPressed() const noexcept { return m_pointerPressed.HasHandlers(); }

    bool InkUnprocessedInput::HasPointerMoved() const noexcept { return m_pointerMoved.HasHandlers(); }

    bool InkUnprocessedInput::HasPointerReleased() const noexcept { return m_pointerReleased.HasHandlers(); }

    bool InkUnprocessedInput::HasPointerLost() const noexcept { return m_pointerLost.HasHandlers(); }

    muxc::InkPresenter InkUnprocessedInput::InkPresenter() { return m_owner.get(); }

    void InkUnprocessedInput::SetOwner(winrt::weak_ref<muxc::InkPresenter> const& owner) { m_owner = owner; }
}
