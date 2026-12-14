// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkStrokeInput.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Mirror of Windows.UI.Input.Inking.InkStrokeInput. Holds the app's handlers; the owning
    // InkPresenter proxy subscribes to the OS presenter's InkStrokeInput on the ink thread and calls
    // the Raise* helpers (marshaled to the UI thread) to fire these events. Agile (default), so the
    // InkPresenter can reach it from the ink thread to raise.
    struct InkStrokeInput : InkStrokeInputT<InkStrokeInput>
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<muxc::InkStrokeInput, winrt::Windows::UI::Core::PointerEventArgs>;

        winrt::event_token StrokeStarted(Handler const& h) { return m_strokeStarted.add(h); }
        void StrokeStarted(winrt::event_token const& t) noexcept { m_strokeStarted.remove(t); }
        winrt::event_token StrokeContinued(Handler const& h) { return m_strokeContinued.add(h); }
        void StrokeContinued(winrt::event_token const& t) noexcept { m_strokeContinued.remove(t); }
        winrt::event_token StrokeEnded(Handler const& h) { return m_strokeEnded.add(h); }
        void StrokeEnded(winrt::event_token const& t) noexcept { m_strokeEnded.remove(t); }
        winrt::event_token StrokeCanceled(Handler const& h) { return m_strokeCanceled.add(h); }
        void StrokeCanceled(winrt::event_token const& t) noexcept { m_strokeCanceled.remove(t); }

        // The ink thread serializes stroke transitions, including strokes that
        // started before a toolbar attached. UI readers only need the count.
        void BeginStroke() noexcept { ++m_activeStrokes; }
        void FinishStroke() noexcept { if (m_activeStrokes.load()) --m_activeStrokes; }
        bool IsInking() const noexcept { return m_activeStrokes.load() != 0; }

        // Internal (not on the winmd surface): raise helpers called by the InkPresenter proxy.
        void RaiseStrokeStarted(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeStarted(*this, a); }
        void RaiseStrokeContinued(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeContinued(*this, a); }
        void RaiseStrokeEnded(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeEnded(*this, a); }
        void RaiseStrokeCanceled(winrt::Windows::UI::Core::PointerEventArgs const& a) { m_strokeCanceled(*this, a); }

        // Internal: whether the app has a handler for an event. Checked on the ink thread before an event is copied, so an
        // event nobody listens to costs nothing. Reads an atomic flag (InkTrackedEvent); an add or remove that races with it
        // decides only that one event.
        bool HasStrokeStarted() const noexcept { return m_strokeStarted.HasHandlers(); }
        bool HasStrokeContinued() const noexcept { return m_strokeContinued.HasHandlers(); }
        bool HasStrokeEnded() const noexcept { return m_strokeEnded.HasHandlers(); }
        bool HasStrokeCanceled() const noexcept { return m_strokeCanceled.HasHandlers(); }

        // Back-pointer to the owning presenter mirror (UWP parity). Weak, so it never keeps the owner
        // alive; returns null once the owner is gone. Set by InkPresenter::Start (post-construction).
        muxc::InkPresenter InkPresenter() { return m_owner.get(); }
        void SetOwner(winrt::weak_ref<muxc::InkPresenter> const& owner) { m_owner = owner; }

    private:
        std::atomic<uint32_t> m_activeStrokes{};
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };
        InkTrackedEvent<Handler> m_strokeStarted;
        InkTrackedEvent<Handler> m_strokeContinued;
        InkTrackedEvent<Handler> m_strokeEnded;
        InkTrackedEvent<Handler> m_strokeCanceled;
    };
}
