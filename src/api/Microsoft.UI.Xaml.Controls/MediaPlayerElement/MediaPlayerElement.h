// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Playback.h"
#include "Controls.MediaPlayerElement.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MediaPlayerElement : generated::MediaPlayerElementT<MediaPlayerElement>
    {
        using Player = mux::runtime::media::Player;
        using PlaybackSource = winrt::Windows::Media::Playback::IMediaPlaybackSource;
        using Transport = Controls::MediaTransportControls;
        using Store = Xaml::implementation::DependencyObject::Source;
        static Media::Stretch DefaultStretch() { return Media::Stretch::Uniform; }

        MediaPlayerElement();
        bool AutoPlay();
        void AutoPlay(bool value) { SetValue(AutoPlayProperty(), box_value(value)); }
        PlaybackSource Source();
        void Source(PlaybackSource const& value) { SetValue(SourceProperty(), value); }
        void SetMediaPlayer(Player const&);
        Transport TransportControls() { tracking.check_thread(); return transport.get(); }
        void TransportControls(Transport const&);

        Object initial(Property const&) override;
        void local_write(Property const&, bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool) override;
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void OnPointerMoved(Input::PointerRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnTapped(Input::TappedRoutedEventArgs const&) override;

    private:
        struct Captions;
        void update_player();
        void update_transport();
        void update_poster();
        void observe_captions();
        void update_captions(Size const& size, bool force);
        bool assigned(Identifier const&);
        mux::runtime::tracker_ref<Transport> transport{ tracking };
        weak_ref<Controls::MediaPlayerPresenter> presenter;
        weak_ref<Controls::ContentPresenter> transportHost;
        weak_ref<Controls::Image> poster;
        weak_ref<Controls::Grid> captionHost;
        std::shared_ptr<Captions> captions;
        uint64_t revision{};
        bool live{}, disconnected{};
    };
}
