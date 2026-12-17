// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INKPRESENTER)
    muxc::CoreWetStrokeUpdateSource CoreWetStrokeUpdateSource::Create(muxc::InkPresenter const& inkPresenter)
    {
        if (!inkPresenter)
        {
            throw winrt::hresult_invalid_argument(L"inkPresenter");
        }
        return winrt::get_self<implementation::InkPresenter>(inkPresenter)->GetWetStrokeUpdateSource();
    }

    void CoreWetStrokeUpdateSource::Attach(inking::Core::CoreWetStrokeUpdateSource const& osSource)
    {
        m_osSource = osSource;

        // Runs on the ink thread inside the OS callback, so handlers see and change the live wet stroke.
        auto forward = [weakSelf = get_weak()](winrt::event<Handler> CoreWetStrokeUpdateSource::* wetStrokeEvent)
        {
            return [weakSelf, wetStrokeEvent](inking::Core::CoreWetStrokeUpdateSource const&, inking::Core::CoreWetStrokeUpdateEventArgs const& args)
            {
                if (auto self = weakSelf.get())
                {
                    (self.get()->*wetStrokeEvent)(*self, args);
                }
            };
        };

        m_osSource.WetStrokeStarting(forward(&CoreWetStrokeUpdateSource::m_wetStrokeStarting));
        m_osSource.WetStrokeContinuing(forward(&CoreWetStrokeUpdateSource::m_wetStrokeContinuing));
        m_osSource.WetStrokeStopping(forward(&CoreWetStrokeUpdateSource::m_wetStrokeStopping));
        m_osSource.WetStrokeCompleted(forward(&CoreWetStrokeUpdateSource::m_wetStrokeCompleted));
        m_osSource.WetStrokeCanceled(forward(&CoreWetStrokeUpdateSource::m_wetStrokeCanceled));
    }
#else
#include "Controls.CoreWetStrokeUpdateSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CoreWetStrokeUpdateSource::CoreWetStrokeUpdateSource(winrt::weak_ref<muxc::InkPresenter> const& owner) : m_owner(owner) {}

    muxc::InkPresenter CoreWetStrokeUpdateSource::InkPresenter() { return m_owner.get(); }

    winrt::event_token CoreWetStrokeUpdateSource::WetStrokeStarting(Handler const& h) { return m_wetStrokeStarting.add(h); }

    void CoreWetStrokeUpdateSource::WetStrokeStarting(winrt::event_token const& t) noexcept { m_wetStrokeStarting.remove(t); }

    winrt::event_token CoreWetStrokeUpdateSource::WetStrokeContinuing(Handler const& h) { return m_wetStrokeContinuing.add(h); }

    void CoreWetStrokeUpdateSource::WetStrokeContinuing(winrt::event_token const& t) noexcept { m_wetStrokeContinuing.remove(t); }

    winrt::event_token CoreWetStrokeUpdateSource::WetStrokeStopping(Handler const& h) { return m_wetStrokeStopping.add(h); }

    void CoreWetStrokeUpdateSource::WetStrokeStopping(winrt::event_token const& t) noexcept { m_wetStrokeStopping.remove(t); }

    winrt::event_token CoreWetStrokeUpdateSource::WetStrokeCompleted(Handler const& h) { return m_wetStrokeCompleted.add(h); }

    void CoreWetStrokeUpdateSource::WetStrokeCompleted(winrt::event_token const& t) noexcept { m_wetStrokeCompleted.remove(t); }

    winrt::event_token CoreWetStrokeUpdateSource::WetStrokeCanceled(Handler const& h) { return m_wetStrokeCanceled.add(h); }

    void CoreWetStrokeUpdateSource::WetStrokeCanceled(winrt::event_token const& t) noexcept { m_wetStrokeCanceled.remove(t); }
}
#endif
