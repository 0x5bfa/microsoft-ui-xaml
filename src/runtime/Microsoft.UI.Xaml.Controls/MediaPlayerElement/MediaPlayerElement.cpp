// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaPlayerElement/MediaPlayerElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaPlayerPresenter/MediaPlayerPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/MediaPlayerElementAutomationPeer/MediaPlayerElementAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    MediaPlayerElement::MediaPlayerElement()
    {
        auto value = Controls::MediaTransportControls();
        value.Visibility(Xaml::Visibility::Collapsed);
        transport.set(value);
    }

    MediaPlayerElement::Object MediaPlayerElement::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return Control::initial(key);
    }

    MediaPlayerElement::Peer MediaPlayerElement::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::MediaPlayerElementAutomationPeer>(
            self().as<Controls::MediaPlayerElement>());
    }

    bool MediaPlayerElement::AutoPlay()
    {
        if (auto player = MediaPlayer()) return player.AutoPlay();
        return unbox_value<bool>(GetValue(AutoPlayProperty()));
    }

    MediaPlayerElement::PlaybackSource MediaPlayerElement::Source()
    {
        if (auto player = MediaPlayer()) return player.Source();
        return GetValue(SourceProperty()).try_as<PlaybackSource>();
    }

    void MediaPlayerElement::SetMediaPlayer(Player const& value)
    {
        // The caller can share either an app player or a XAML-created player.
        // Never close the old engine on replacement or final release.
        update(MediaPlayerDescriptor, Store::Local, value);
    }

    bool MediaPlayerElement::assigned(Identifier const& id)
    {
        return ReadLocalValue(id) != mux::runtime::unset_value() || styled.contains(&mux::runtime::descriptor(id));
    }

    void MediaPlayerElement::local_write(Property const& key, bool clear)
    {
        Control::local_write(key, clear);
        if (clear) return;
        // Writing the default value is still an explicit instruction (and
        // does not cause a DP change notification).
        if (&key == &AutoPlayDescriptor || &key == &SourceDescriptor)
        {
            auto player = MediaPlayer();
            if (!player) SetMediaPlayer(Player{});
            else if (&key == &AutoPlayDescriptor && live)
            {
                auto value = unbox_value<bool>(GetValue(AutoPlayProperty()));
                if (player.AutoPlay() != value) player.AutoPlay(value);
            }
            else if (&key == &SourceDescriptor && !GetValue(SourceProperty()) && player.Source())
            {
                // An app-supplied player may have a source while the DP is still null.
                player.Source(nullptr);
            }
        }
    }

    void MediaPlayerElement::update_player()
    {
        if (auto player = MediaPlayer())
        {
            if (live && assigned(AutoPlayProperty())) player.AutoPlay(unbox_value<bool>(GetValue(AutoPlayProperty())));
            if (assigned(SourceProperty()))
            {
                auto source = GetValue(SourceProperty()).try_as<PlaybackSource>();
                if (player.Source() != source) player.Source(source);
            }
        }
        update_transport();
        observe_captions();
    }

    void MediaPlayerElement::TransportControls(Transport const& value)
    {
        tracking.check_thread();
        auto previous = transport.get();
        if (previous == value) return;
        if (previous) get_self<MediaTransportControls>(previous)->attach(nullptr);
        transport.set(value);
        update_transport();
    }

    void MediaPlayerElement::update_transport()
    {
        auto control = transport.get();
        auto show = control && AreTransportControlsEnabled();
        if (auto host = transportHost.get())
        {
            if (host.Content() != control) host.Content(control);
            host.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        if (control)
        {
            auto owner = show && !disconnected ? self().as<Controls::MediaPlayerElement>() : nullptr;
            get_self<MediaTransportControls>(control)->attach(owner);
            control.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        InvalidateMeasure();
    }

    void MediaPlayerElement::update_poster()
    {
        if (auto image = poster.get())
            image.Visibility(PosterSource() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
    }

    void MediaPlayerElement::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            if (auto host = transportHost.get()) host.Content(nullptr);
            if (auto view = presenter.get()) get_self<MediaPlayerPresenter>(view)->owner = nullptr;
            if (auto grid = captionHost.get()) grid.Children().Clear();
            transportHost = nullptr;
            presenter = nullptr;
            captionHost = nullptr;
            poster = nullptr;
            captions.reset();
            ++revision;
        }
        Control::replaced(key, old, next);
        if (&key == &MediaPlayerDescriptor) update_player();
        else if (&key == &SourceDescriptor || &key == &AutoPlayDescriptor)
        {
            auto player = MediaPlayer();
            if (!player) SetMediaPlayer(Player{});
            else if (&key == &SourceDescriptor) player.Source(next.try_as<PlaybackSource>());
            else if (live) player.AutoPlay(unbox_value<bool>(next));
        }
        else if (&key == &AreTransportControlsEnabledDescriptor) update_transport();
        else if (&key == &PosterSourceDescriptor) update_poster();
        else if (&key == &StretchDescriptor || &key == &IsFullWindowDescriptor)
        {
            update_captions(RenderSize(), true);
            InvalidateMeasure();
        }
    }

    void MediaPlayerElement::changing_root(bool entering)
    {
        live = entering;
        disconnected = !entering;
        auto player = MediaPlayer();
        if (entering)
        {
            if (player && assigned(AutoPlayProperty())) player.AutoPlay(unbox_value<bool>(GetValue(AutoPlayProperty())));
        }
        else if (auto current = host(); current && current->closing && player)
        {
            // Normal reparenting must not interrupt a shared player.
            try
            {
                if (auto session = mux::runtime::media::current_session(player))
                {
                    auto state = session.PlaybackState();
                    if (state == mux::runtime::media::State::Playing || state == mux::runtime::media::State::Buffering)
                        player.Pause();
                }
            }
            catch (hresult_error const&) {} // The app may have closed it already.
        }
        update_transport();
        observe_captions();
    }

    MediaPlayerElement::Visual MediaPlayerElement::default_content()
    {
        Controls::Grid layout;
        layout.Name(L"LayoutRoot");
        get_self<Xaml::implementation::FrameworkElement>(layout.as<Element>())->scopeRoot = true;
        Controls::Border background;
        background.Background(Media::SolidColorBrush({ 0, 255, 255, 255 }));
        layout.Children().Append(background);
        Controls::Image image;
        image.Name(L"PosterImage");
        template_binding(image, Controls::Image::SourceProperty(), PosterSourceProperty());
        template_binding(image, Controls::Image::StretchProperty(), StretchProperty());
        layout.Children().Append(image);
        Controls::MediaPlayerPresenter video;
        video.Name(L"MediaPlayerPresenter");
        template_binding(video, Controls::MediaPlayerPresenter::StretchProperty(), StretchProperty());
        template_binding(video, Controls::MediaPlayerPresenter::MediaPlayerProperty(), MediaPlayerProperty());
        layout.Children().Append(video);
        Controls::ContentPresenter controls;
        controls.Name(L"TransportControlsPresenter");
        layout.Children().Append(controls);
        Controls::Grid overlay;
        overlay.Name(L"TimedTextSourcePresenter");
        overlay.IsHitTestVisible(false);
        layout.Children().Append(overlay);
        return layout;
    }

    void MediaPlayerElement::OnApplyTemplate()
    {
        auto video = GetTemplateChild(L"MediaPlayerPresenter").try_as<Controls::MediaPlayerPresenter>();
        presenter = video;
        if (video) get_self<MediaPlayerPresenter>(video)->owner = element();
        transportHost = GetTemplateChild(L"TransportControlsPresenter").try_as<Controls::ContentPresenter>();
        poster = GetTemplateChild(L"PosterImage").try_as<Controls::Image>();
        captionHost = GetTemplateChild(L"TimedTextSourcePresenter").try_as<Controls::Grid>();
        update_transport();
        update_poster();
        observe_captions();
    }

    MediaPlayerElement::Size MediaPlayerElement::MeasureOverride(Size const& available)
    {
        if (auto video = presenter.get(); video && !IsFullWindow())
        {
            auto desired = get_self<MediaPlayerPresenter>(video)->MeasureOverride(available);
            if (desired.Width > 0 && desired.Height > 0) return Control::MeasureOverride(desired);
        }
        return Control::MeasureOverride(available);
    }

    MediaPlayerElement::Size MediaPlayerElement::ArrangeOverride(Size const& size)
    {
        auto arranged = Control::ArrangeOverride(size);
        update_captions(arranged, false);
        return arranged;
    }

    void MediaPlayerElement::OnPointerMoved(Input::PointerRoutedEventArgs const& args)
    {
        if (args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch) return;
        if (auto controls = transport.get(); controls && AreTransportControlsEnabled())
            get_self<MediaTransportControls>(controls)->activity();
    }

    void MediaPlayerElement::OnPointerEntered(Input::PointerRoutedEventArgs const& args) { OnPointerMoved(args); }

    void MediaPlayerElement::OnTapped(Input::TappedRoutedEventArgs const& args)
    {
        if (args.Handled()) return;
        if (auto controls = transport.get(); controls && AreTransportControlsEnabled())
        {
            for (auto from = args.OriginalSource().try_as<Visual>(); from; from = node(from).visual_parent())
                if (from == controls) return;
            get_self<MediaTransportControls>(controls)->toggle();
        }
    }
}
