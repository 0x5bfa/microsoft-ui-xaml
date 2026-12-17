// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InkStrokeInput.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::event_token InkStrokeInput::StrokeStarted(Handler const& h) { return m_strokeStarted.add(h); }

    void InkStrokeInput::StrokeStarted(winrt::event_token const& t) noexcept { m_strokeStarted.remove(t); }

    winrt::event_token InkStrokeInput::StrokeContinued(Handler const& h) { return m_strokeContinued.add(h); }

    void InkStrokeInput::StrokeContinued(winrt::event_token const& t) noexcept { m_strokeContinued.remove(t); }

    winrt::event_token InkStrokeInput::StrokeEnded(Handler const& h) { return m_strokeEnded.add(h); }

    void InkStrokeInput::StrokeEnded(winrt::event_token const& t) noexcept { m_strokeEnded.remove(t); }

    winrt::event_token InkStrokeInput::StrokeCanceled(Handler const& h) { return m_strokeCanceled.add(h); }

    void InkStrokeInput::StrokeCanceled(winrt::event_token const& t) noexcept { m_strokeCanceled.remove(t); }

    void InkStrokeInput::BeginStroke() noexcept { ++m_activeStrokes; }

    void InkStrokeInput::FinishStroke() noexcept { if (m_activeStrokes.load()) --m_activeStrokes; }

    bool InkStrokeInput::IsInking() const noexcept { return m_activeStrokes.load() != 0; }

    void InkStrokeInput::RaiseStrokeStarted(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeStarted(*this, a); }

    void InkStrokeInput::RaiseStrokeContinued(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeContinued(*this, a); }

    void InkStrokeInput::RaiseStrokeEnded(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeEnded(*this, a); }

    void InkStrokeInput::RaiseStrokeCanceled(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeCanceled(*this, a); }

    bool InkStrokeInput::HasStrokeStarted() const noexcept { return m_strokeStarted.HasHandlers(); }

    bool InkStrokeInput::HasStrokeContinued() const noexcept { return m_strokeContinued.HasHandlers(); }

    bool InkStrokeInput::HasStrokeEnded() const noexcept { return m_strokeEnded.HasHandlers(); }

    bool InkStrokeInput::HasStrokeCanceled() const noexcept { return m_strokeCanceled.HasHandlers(); }

    muxc::InkPresenter InkStrokeInput::InkPresenter() { return m_owner.get(); }

    void InkStrokeInput::SetOwner(winrt::weak_ref<muxc::InkPresenter> const& owner) { m_owner = owner; }
}
