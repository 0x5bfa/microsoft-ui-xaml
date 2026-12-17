// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkCanvas/InkInput.h"
#include "Controls.CoreWetStrokeUpdateSource.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Mirror of Windows.UI.Input.Inking.Core.CoreWetStrokeUpdateSource, returned by
    // CoreWetStrokeUpdateSource.Create(InkPresenter). The OS source only accepts handlers on the thread that
    // owns the OS presenter (CCallbackHelper::add_WetStrokeUpdateHandler checks it; RPC_E_WRONG_THREAD
    // otherwise), which is the ink thread here. So this mirror subscribes to the OS source once on the ink
    // thread and re-raises each event synchronously, with the OS args, inside the OS callback, so app handlers
    // can change NewInkPoints / Disposition as in UWP. App handlers attach on any thread (winrt::event is
    // thread-safe).
    struct CoreWetStrokeUpdateSource : CoreWetStrokeUpdateSourceT<CoreWetStrokeUpdateSource>
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<muxc::CoreWetStrokeUpdateSource, inking::Core::CoreWetStrokeUpdateEventArgs>;

        CoreWetStrokeUpdateSource(winrt::weak_ref<muxc::InkPresenter> const& owner);

        static muxc::CoreWetStrokeUpdateSource Create(muxc::InkPresenter const& inkPresenter);

        muxc::InkPresenter InkPresenter();

        winrt::event_token WetStrokeStarting(Handler const& h);
        void WetStrokeStarting(winrt::event_token const& t) noexcept;
        winrt::event_token WetStrokeContinuing(Handler const& h);
        void WetStrokeContinuing(winrt::event_token const& t) noexcept;
        winrt::event_token WetStrokeStopping(Handler const& h);
        void WetStrokeStopping(winrt::event_token const& t) noexcept;
        winrt::event_token WetStrokeCompleted(Handler const& h);
        void WetStrokeCompleted(winrt::event_token const& t) noexcept;
        winrt::event_token WetStrokeCanceled(Handler const& h);
        void WetStrokeCanceled(winrt::event_token const& t) noexcept;

        // Internal (not on the winmd surface). Subscribes to the OS source and forwards its events. Called once,
        // on the ink thread, where the OS source accepts handlers.
        void Attach(inking::Core::CoreWetStrokeUpdateSource const& osSource);

    private:
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };

        // The OS source this mirror fronts. Only touched on the ink thread (Attach); kept so the OS handlers
        // stay registered for the presenter's lifetime.
        inking::Core::CoreWetStrokeUpdateSource m_osSource{ nullptr };

        winrt::event<Handler> m_wetStrokeStarting;
        winrt::event<Handler> m_wetStrokeContinuing;
        winrt::event<Handler> m_wetStrokeStopping;
        winrt::event<Handler> m_wetStrokeCompleted;
        winrt::event<Handler> m_wetStrokeCanceled;
    };
}
