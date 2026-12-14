// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MediaTransportControls.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaPlayerElement/Playback.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MediaTransportControls : generated::MediaTransportControlsT<MediaTransportControls>
    {
        using Player = mux::runtime::media::Player;
        using Time = mux::runtime::media::Time;
        using ButtonPart = Primitives::ButtonBase;
        using SliderPart = Controls::Slider;
        using Timer = UI::Dispatching::DispatcherQueueTimer;

        static bool DefaultIsVolumeEnabled() { return true; }
        static bool DefaultIsVolumeButtonVisible() { return true; }
        static bool DefaultIsZoomEnabled() { return true; }
        static bool DefaultIsZoomButtonVisible() { return true; }
        static bool DefaultIsSeekBarVisible() { return true; }
        static bool DefaultIsSeekEnabled() { return true; }
        static bool DefaultShowAndHideAutomatically() { return true; }

        MediaTransportControls();
        ~MediaTransportControls();
        Object initial(Property const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool) override;
        void OnApplyTemplate() override;
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        Size ArrangeOverride(Size const&) override;
        void update_state(bool) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerMoved(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;

        void Show();
        void Hide();
        void attach(Controls::MediaPlayerElement const& value);
        void activity();
        void toggle();
        double panel_height();

    private:
        struct Events;
        struct Parts;
        struct Position;
        std::shared_ptr<Events> events;
        std::unique_ptr<Parts> parts;
        std::shared_ptr<Position> position;
        weak_ref<Controls::MediaPlayerElement> parent;
        Timer timeout{ nullptr }, tick{ nullptr };
        uint64_t version{}, preview{};
        bool verticalVolume{};
        bool shown{ true }, pressed{}, over{}, focused{}, updating{}, scrubbing{}, playing{}, buffering{}, audioOnly{}, suspended{};
        hstring error;
        double panelWidth{ INFINITY };
        void reset_parts();
        void connect_player();
        void set_shown(bool);
        void schedule_hide();
        void track_panel(Input::PointerRoutedEventArgs const&);
        void sync(bool transition = true);
        void update_position();
        void update_volume();
        void update_commands();
        void command(hstring const&, ButtonPart const&);
        void menu(hstring const&, ButtonPart const&);
        void cast(ButtonPart const&);
        void scrub(bool);
        void seek(double);
        void thumbnail(SliderPart const&);
        void volume(SliderPart const&);
        void layout_commands();
        void attach_slider(SliderPart const&, bool seek);
        void attach_button(hstring const&, ButtonPart const&);

        template<class T> T part(hstring const& name)
        {
            return find_part(name).template try_as<T>();
        }
        Element find_part(hstring const&);
    };
}
