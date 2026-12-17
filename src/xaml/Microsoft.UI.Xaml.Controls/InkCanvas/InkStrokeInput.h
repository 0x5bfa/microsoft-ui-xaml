// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkCanvas/InkInput.h"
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

        winrt::event_token StrokeStarted(Handler const& h);
        void StrokeStarted(winrt::event_token const& t) noexcept;
        winrt::event_token StrokeContinued(Handler const& h);
        void StrokeContinued(winrt::event_token const& t) noexcept;
        winrt::event_token StrokeEnded(Handler const& h);
        void StrokeEnded(winrt::event_token const& t) noexcept;
        winrt::event_token StrokeCanceled(Handler const& h);
        void StrokeCanceled(winrt::event_token const& t) noexcept;

        // The ink thread serializes stroke transitions, including strokes that
        // started before a toolbar attached. UI readers only need the count.
        void BeginStroke() noexcept;
        void FinishStroke() noexcept;
        bool IsInking() const noexcept;

        // Internal (not on the winmd surface): raise helpers called by the InkPresenter proxy.
        void RaiseStrokeStarted(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaiseStrokeContinued(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaiseStrokeEnded(winrt::Windows::UI::Core::PointerEventArgs const& a);
        void RaiseStrokeCanceled(winrt::Windows::UI::Core::PointerEventArgs const& a);

        // Internal: whether the app has a handler for an event. Checked on the ink thread before an event is copied, so an
        // event nobody listens to costs nothing. Reads an atomic flag (InkTrackedEvent); an add or remove that races with it
        // decides only that one event.
        bool HasStrokeStarted() const noexcept;
        bool HasStrokeContinued() const noexcept;
        bool HasStrokeEnded() const noexcept;
        bool HasStrokeCanceled() const noexcept;

        // Back-pointer to the owning presenter mirror (UWP parity). Weak, so it never keeps the owner
        // alive; returns null once the owner is gone. Set by InkPresenter::Start (post-construction).
        muxc::InkPresenter InkPresenter();
        void SetOwner(winrt::weak_ref<muxc::InkPresenter> const& owner);

    private:
        std::atomic<uint32_t> m_activeStrokes{};
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };
        InkTrackedEvent<Handler> m_strokeStarted;
        InkTrackedEvent<Handler> m_strokeContinued;
        InkTrackedEvent<Handler> m_strokeEnded;
        InkTrackedEvent<Handler> m_strokeCanceled;
    };
}
