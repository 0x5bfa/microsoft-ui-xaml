// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.mux.h"
#include "MediaParts.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        struct CommandPart
        {
            wchar_t const* name;
            Controls::Symbol symbol;
            int order;
            UINT id;
            wchar_t const* label;
        };
        using Glyph = Controls::Symbol;
        constexpr CommandPart commands[]{
            { L"VolumeMuteButton", Glyph::Volume, 19, 5263, L"Volume" },
            { L"CCSelectionButton", Glyph::ClosedCaption, 15, 5287, L"Show closed caption menu" },
            { L"AudioTracksSelectionButton", Glyph::Audio, 13, 5277, L"Show audio selection menu" },
            { L"StopButton", Glyph::Stop, 7, 5291, L"Stop" },
            { L"SkipBackwardButton", Glyph::Back, 5, 5310, L"Skip Backward" },
            { L"PreviousTrackButton", Glyph::Previous, 3, 5322, L"Previous Track" },
            { L"RewindButton", Glyph::Back, 1, 5290, L"Rewind" },
            { L"PlayPauseButton", Glyph::Play, 23, 5252, L"Play" },
            { L"FastForwardButton", Glyph::Forward, 1, 5289, L"Fast forward" },
            { L"NextTrackButton", Glyph::Next, 3, 5321, L"Next Track" },
            { L"SkipForwardButton", Glyph::Forward, 5, 5320, L"Skip Forward" },
            { L"PlaybackRateButton", Glyph::More, 10, 5288, L"Show playback rate list" },
            { L"RepeatButton", Glyph::RepeatAll, 1, 5339, L"Repeat None" },
            { L"ZoomButton", Glyph::Zoom, 9, 5306, L"Aspect Ratio" },
            { L"CastButton", Glyph::Remote, 11, 5304, L"Cast to Device" }
        };

        void label(Xaml::FrameworkElement const& target, hstring const& text)
        {
            using AP = Automation::AutomationProperties;
            auto before = AP::GetName(target);
            if (before == text) return;
            AP::SetName(target, text);
            Controls::ToolTipService::SetToolTip(target, box_value(text));
            if (auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(target))
                peer.RaisePropertyChangedEvent(Automation::AutomationElementIdentifiers::NameProperty(),
                    box_value(before), box_value(text));
        }

        void visible(Xaml::UIElement const& value, bool show)
        {
            if (value) value.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }

        void state_group(Xaml::FrameworkElement const& root, hstring const& name,
            std::initializer_list<wchar_t const*> names)
        {
            Xaml::VisualStateGroup group;
            get_self<Xaml::implementation::VisualStateGroup>(group)->name = name;
            for (auto entry : names)
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = entry;
                group.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(root).Append(group);
        }
    }

    MediaTransportControls::Visual MediaTransportControls::default_content()
    {
        // Mirror the named parts of MediaTransportControls.xaml when the
        // host supplies no theme dictionary. Custom templates use the same
        // event subscriptions, state changes and command sizing below.
        auto dimension = [&](hstring const& key, double fallback)
        {
            if (auto value = resource(key)) return unbox_value_or<double>(*value, fallback);
            return fallback;
        };
        auto brush = [&](hstring const& key, winrt::Windows::UI::Color fallback) -> Media::Brush
        {
            if (auto value = resource(key))
                if (auto result = value->try_as<Media::Brush>()) return result;
            return Media::SolidColorBrush(fallback);
        };
        auto width = dimension(L"MediaTransportControlsAppBarButtonWidth", 40.);
        auto height = dimension(L"MediaTransportControlsAppBarButtonHeight", 40.);
        auto sliderHeight = dimension(L"MediaTransportControlsSliderHeight", 32.);
        // Keep the video area interactive while the panel itself is hidden.
        Controls::Grid root;
        root.Name(L"RootGrid");
        root.Background(Media::SolidColorBrush({ 0, 0, 0, 0 }));
        Controls::Border frame;
        frame.Name(L"ControlPanel_ControlPanelVisibilityStates_Border");
        frame.VerticalAlignment(Xaml::VerticalAlignment::Bottom);
        frame.BorderBrush(brush(L"MediaTransportControlsBorderBrush", { 60, 128, 128, 128 }));
        auto border = dimension(L"MediaTransportControlsBorderThickness", 1.);
        frame.BorderThickness({ border, border, border, border });
        auto corners = resource(L"OverlayCornerRadius");
        frame.CornerRadius(corners ? unbox_value_or<Xaml::CornerRadius>(*corners, Xaml::CornerRadius{ 8, 8, 8, 8 }) :
            Xaml::CornerRadius{ 8, 8, 8, 8 });
        root.MaxWidth(dimension(L"MediaTransportControlsMaxWidth", 720.));
        get_self<Xaml::implementation::FrameworkElement>(root.as<Element>())->scopeRoot = true;
        state_group(root, L"ControlPanelVisibilityStates", { L"ControlPanelFadeIn", L"ControlPanelFadeOut" });
        state_group(root, L"MediaStates", { L"Normal", L"Loading", L"Error", L"Disabled", L"Buffering" });
        state_group(root, L"PlayPauseStates", { L"PlayState", L"PauseState" });
        state_group(root, L"VolumeMuteStates", { L"MuteState", L"VolumeState" });
        state_group(root, L"MediaTransportControlMode", { L"CompactMode", L"NormalMode" });
        state_group(root, L"RepeatStates", { L"RepeatNoneState", L"RepeatOneState", L"RepeatAllState" });
        state_group(root, L"AudioSelectionAvailablityStates", { L"AudioSelectionAvailable", L"AudioSelectionUnavailable" });
        state_group(root, L"CCSelectionAvailablityStates", { L"CCSelectionAvailable", L"CCSelectionUnavailable" });
        Controls::StackPanel panel;
        panel.Name(L"ControlPanelGrid");
        panel.Background(brush(L"MediaTransportControlsPanelBackground", { 220, 32, 32, 32 }));
        frame.Child(panel);
        root.Children().Append(frame);
        Controls::TextBlock message;
        message.Name(L"ErrorTextBlock");
        panel.Children().Append(message);
        Controls::Grid track;
        track.Name(L"MediaTransportControls_Timeline_Grid");
        Controls::Border left;
        left.Name(L"LeftSidePlayBorder");
        left.HorizontalAlignment(Xaml::HorizontalAlignment::Left);
        Controls::AppBarButton play;
        play.Name(L"PlayPauseButtonOnLeft");
        play.Icon(Controls::SymbolIcon(Glyph::Play));
        play.Width(width);
        play.Height(height);
        left.Child(play);
        track.Children().Append(left);
        SliderPart seekBar;
        seekBar.Name(L"ProgressSlider");
        seekBar.Maximum(100);
        seekBar.Height(sliderHeight);
        seekBar.MinWidth(80);
        seekBar.StepFrequency(.01);
        seekBar.IsThumbToolTipEnabled(false);
        track.Children().Append(seekBar);
        panel.Children().Append(track);
        Controls::ProgressBar progress;
        progress.Name(L"BufferingProgressBar");
        progress.Height(4);
        progress.IsIndeterminate(true);
        panel.Children().Append(progress);
        Controls::Grid times;
        times.Name(L"TimeTextGrid");
        for (auto name : { L"TimeElapsedElement", L"TimeRemainingElement" })
        {
            Controls::TextBlock time;
            time.Name(name);
            time.HorizontalAlignment(times.Children().Size() ? Xaml::HorizontalAlignment::Right : Xaml::HorizontalAlignment::Left);
            time.Foreground(brush(L"MediaTransportControlsFillMediaText", { 255, 255, 255, 255 }));
            times.Children().Append(time);
        }
        panel.Children().Append(times);
        Controls::CommandBar bar;
        bar.Name(L"MediaControlsCommandBar");
        bar.IsDynamicOverflowEnabled(false);
        bar.DefaultLabelPosition(Controls::CommandBarDefaultLabelPosition::Collapsed);
        bar.Background(Media::SolidColorBrush({ 0, 0, 0, 0 }));
        bar.OverflowButtonVisibility(Controls::CommandBarOverflowButtonVisibility::Collapsed);
        auto separator = [&](hstring const& name)
        {
            Controls::AppBarSeparator line;
            line.Name(name);
            line.Width(0);
            bar.PrimaryCommands().Append(line);
        };
        for (auto const& spec : commands)
        {
            hstring name{ spec.name };
            if (name == L"StopButton") separator(L"LeftSeparator");
            if (name == L"RepeatButton") separator(L"RightSeparator");
            ButtonPart button{ nullptr };
            if (name == L"RepeatButton")
            {
                Controls::AppBarToggleButton repeat;
                repeat.Icon(Controls::SymbolIcon(spec.symbol));
                button = repeat;
            }
            else
            {
                Controls::AppBarButton item;
                item.Icon(Controls::SymbolIcon(spec.symbol));
                if (name == L"VolumeMuteButton")
                {
                    Controls::Flyout flyout;
                    Controls::StackPanel group;
                    group.Orientation(Controls::Orientation::Horizontal);
                    Controls::AppBarButton mute;
                    mute.Name(L"AudioMuteButton");
                    mute.Icon(Controls::SymbolIcon(Glyph::Volume));
                    group.Children().Append(mute);
                    SliderPart slider;
                    slider.Name(L"VolumeSlider");
                    slider.Maximum(100);
                    slider.Width(dimension(L"MediaTransportControlsSliderWidth", 190.));
                    slider.Height(sliderHeight);
                    slider.IsThumbToolTipEnabled(false);
                    group.Children().Append(slider);
                    Controls::TextBlock text;
                    text.Name(L"VolumeValue");
                    group.Children().Append(text);
                    flyout.Content(group);
                    item.Flyout(flyout);
                }
                button = item;
            }
            button.Name(name);
            button.Width(width);
            button.Height(height);
            Controls::MediaTransportControlsHelper::SetDropoutOrder(button, spec.order);
            bar.PrimaryCommands().Append(button.as<Controls::ICommandBarElement>());
        }
        panel.Children().Append(bar);
        return root;
    }

    MediaTransportControls::Element MediaTransportControls::find_part(hstring const& name)
    {
        if (!parts) return nullptr;
        if (auto found = parts->named.find(name); found != parts->named.end()) return found->second.get();
        auto result = GetTemplateChild(name).try_as<Element>();
        if (result) parts->named[name] = result;
        return result;
    }

    void MediaTransportControls::attach_button(hstring const& name, ButtonPart const& button)
    {
        if (!button) return;
        parts->clicks.push_back(button.Click(auto_revoke, [weak = get_weak(), name](Object const& sender, auto const&)
        {
            if (auto target = weak.get()) target->command(name, sender.as<ButtonPart>());
        }));
    }

    void MediaTransportControls::OnApplyTemplate()
    {
        reset_parts();
        parts = std::make_unique<Parts>();
        auto bar = part<Controls::CommandBar>(L"MediaControlsCommandBar");
        if (bar)
            for (auto const& entry : bar.PrimaryCommands())
                if (auto view = entry.try_as<Element>(); view && !view.Name().empty()) parts->named[view.Name()] = view;
        if (auto volume = part<Controls::Button>(L"VolumeMuteButton"))
            if (auto flyout = volume.Flyout().try_as<Controls::Flyout>())
                if (auto group = flyout.Content().try_as<Element>())
                    for (auto name : { L"VolumeSlider", L"AudioMuteButton", L"VolumeValue" })
                        if (auto child = group.FindName(name).try_as<Element>()) parts->named[name] = child;
        for (auto const& entry : commands)
        {
            if (auto button = part<ButtonPart>(entry.name))
            {
                attach_button(entry.name, button);
                label(button, media::resource(entry.id, entry.label));
            }
        }
        for (auto name : { L"PlayPauseButtonOnLeft", L"AudioMuteButton", L"VolumeButton",
            L"AudioSelectionButton", L"FullWindowButton" })
            attach_button(name, part<ButtonPart>(name));
        if (auto target = part<Element>(L"AvailableAudioTracksMenuFlyoutTarget"))
            if (auto flyout = Primitives::FlyoutBase::GetAttachedFlyout(target)) flyout.ShouldConstrainToRootBounds(true);
        if (auto volume = part<ButtonPart>(L"VolumeButton")) label(volume, media::resource(5263, L"Volume"));
        if (auto audio = part<ButtonPart>(L"AudioSelectionButton")) label(audio, media::resource(5277, L"Show audio selection menu"));
        for (auto name : { L"TimeElapsedElement", L"TimeRemainingElement" }) attach_button(name, part<ButtonPart>(name));
        for (auto name : { L"HorizontalVolumeSlider", L"VerticalVolumeSlider", L"VolumeSlider" })
            if (auto slider = part<SliderPart>(name)) attach_slider(slider, false);
        if (auto seekBar = part<SliderPart>(L"ProgressSlider")) attach_slider(seekBar, true);
        if (auto text = part<Element>(L"TimeElapsedElement")) label(text, media::resource(5254, L"Time elapsed"));
        if (auto text = part<Element>(L"TimeRemainingElement")) label(text, media::resource(5256, L"Time remaining"));
        if (auto barPart = part<Element>(L"BufferingProgressBar")) label(barPart, media::resource(5260, L"Buffering Progress"));
        connect_player();
    }

    void MediaTransportControls::update_state(bool transition)
    {
        if (!parts || updating) return;
        updating = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ updating };
        auto binding = events;
        auto state = media::State::None;
        try { if (binding) state = binding->session.PlaybackState(); }
        catch (hresult_error const&) { events.reset(); binding.reset(); playing = false; }
        auto loading = state == media::State::Opening;
        auto isBuffering = state == media::State::Buffering;
        auto disabled = !IsEnabled() || !parent.get();
        go_to_state(disabled ? L"Disabled" : !error.empty() ? L"Error" : loading ? L"Loading" :
            isBuffering ? L"Buffering" : L"Normal", transition);
        go_to_state(IsCompact() ? L"CompactMode" : L"NormalMode", transition);
        go_to_state(playing ? L"PauseState" : L"PlayState", transition);
        go_to_state(shown ? L"ControlPanelFadeIn" : L"ControlPanelFadeOut", transition);
        go_to_state(focused ? L"Focused" : L"Unfocused", transition);
        if (auto panel = part<Element>(L"ControlPanel_ControlPanelVisibilityStates_Border"))
        {
            panel.IsHitTestVisible(shown);
            if (!Template()) panel.Opacity(shown ? 1 : 0);
        }
        if (auto message = part<Controls::TextBlock>(L"ErrorTextBlock"))
        {
            message.Text(error);
            visible(message, !error.empty());
        }
        visible(part<Element>(L"BufferingProgressBar"), isBuffering || loading);
        visible(part<Element>(L"TimeTextGrid"), IsSeekBarVisible() && !IsCompact());
        visible(part<Element>(L"LeftSidePlayBorder"), IsCompact());
        if (auto slider = part<SliderPart>(L"ProgressSlider"))
        {
            visible(slider, IsSeekBarVisible());
            slider.TabIndex(1);
            if (!Template())
            {
                Xaml::Thickness margin{ 7, 2, 7, 1 };
                if (auto value = resource(IsCompact() ? L"MediaTransportControlsProgressSliderCompactMargin" :
                    L"MediaTransportControlsProgressSliderMargin"))
                    margin = unbox_value_or<Xaml::Thickness>(*value, margin);
                if (IsCompact())
                    if (auto left = part<ButtonPart>(L"PlayPauseButtonOnLeft")) margin.Left += left.Width();
                slider.Margin(margin);
            }
        }
        if (auto bar = part<Controls::CommandBar>(L"MediaControlsCommandBar")) bar.TabIndex(IsCompact() ? 2 : 0);
        if (auto left = part<ButtonPart>(L"PlayPauseButtonOnLeft")) left.TabIndex(0);
        update_commands();
        update_volume();
        update_position();
        if (tick)
        {
            if (shown && playing && !scrubbing) tick.Start();
            else tick.Stop();
        }
    }

    void MediaTransportControls::update_commands()
    {
        auto binding = events;
        auto manager = binding ? binding->player.CommandManager() : nullptr;
        bool onBreak = binding && binding->breaks && binding->breaks.CurrentBreak();
        bool ready = binding && !onBreak && error.empty();
        bool canSeek = ready && binding->session.CanSeek() && manager.PositionBehavior().IsEnabled();
        bool audio = binding && binding->item && binding->item.AudioTracks().Size() > 1;
        bool captions{};
        if (binding && binding->item)
            for (auto const& track : binding->item.TimedMetadataTracks())
            {
                using Kind = winrt::Windows::Media::Core::TimedMetadataKind;
                auto kind = track.TimedMetadataKind();
                captions |= kind == Kind::Caption || kind == Kind::Subtitle || kind == Kind::ImageSubtitle;
            }
        go_to_state(audio ? L"AudioSelectionAvailable" : L"AudioSelectionUnavailable", false);
        go_to_state(captions ? L"CCSelectionAvailable" : L"CCSelectionUnavailable", false);
        auto show = [&](hstring const& name, bool display, bool enabled)
        {
            if (auto control = part<Controls::Control>(name))
            {
                control.IsEnabled(enabled && IsEnabled());
                parts->visible[name] = display;
                if (!Controls::MediaTransportControlsHelper::GetDropoutOrder(control)) visible(control, display);
            }
        };
        bool play = binding && (playing ? manager.PauseBehavior().IsEnabled() : manager.PlayBehavior().IsEnabled());
        show(L"PlayPauseButton", !IsCompact(), play);
        show(L"PlayPauseButtonOnLeft", IsCompact(), play);
        for (auto name : { L"PlayPauseButton", L"PlayPauseButtonOnLeft" })
            if (auto button = part<ButtonPart>(name))
            {
                label(button, playing ? media::resource(5253, L"Pause") : media::resource(5252, L"Play"));
                if (auto icon = button.try_as<Controls::AppBarButton>(); icon && !Template())
                    icon.Icon().as<Controls::SymbolIcon>().Symbol(playing ? Glyph::Pause : Glyph::Play);
            }
        show(L"VolumeMuteButton", IsVolumeButtonVisible(), IsVolumeEnabled() && binding);
        show(L"VolumeButton", IsVolumeButtonVisible(), IsVolumeEnabled() && binding);
        show(L"CCSelectionButton", captions, ready);
        show(L"AudioTracksSelectionButton", audio, ready);
        show(L"AudioSelectionButton", audio, ready);
        show(L"StopButton", IsStopButtonVisible(), ready && IsStopEnabled());
        show(L"SkipBackwardButton", IsSkipBackwardButtonVisible(), canSeek && IsSkipBackwardEnabled());
        show(L"SkipForwardButton", IsSkipForwardButtonVisible(), canSeek && IsSkipForwardEnabled());
        show(L"PreviousTrackButton", IsPreviousTrackButtonVisible(), ready && manager.PreviousBehavior().IsEnabled());
        show(L"NextTrackButton", IsNextTrackButtonVisible(), ready && manager.NextBehavior().IsEnabled());
        show(L"ZoomButton", IsZoomButtonVisible(), IsZoomEnabled() && ready);
        show(L"CastButton", !!binding, ready);
        show(L"PlaybackRateButton", IsPlaybackRateButtonVisible(), ready && IsPlaybackRateEnabled() && manager.RateBehavior().IsEnabled());
        show(L"RepeatButton", IsRepeatButtonVisible(), ready && IsRepeatEnabled() && manager.AutoRepeatModeBehavior().IsEnabled());
        int mode = binding ? binding->repeat_mode() : 0;
        go_to_state(mode == 1 ? L"RepeatOneState" : mode == 2 ? L"RepeatAllState" : L"RepeatNoneState", false);
        if (auto repeat = part<ButtonPart>(L"RepeatButton"))
        {
            label(repeat, media::resource(5339 + mode, mode == 1 ? L"Repeat One" : mode == 2 ? L"Repeat All" : L"Repeat None"));
            if (auto toggle = repeat.try_as<Primitives::ToggleButton>()) toggle.IsChecked(mode != 0);
            if (auto button = repeat.try_as<Controls::AppBarToggleButton>(); button && !Template())
                button.Icon().as<Controls::SymbolIcon>().Symbol(mode == 1 ? Glyph::RepeatOne : Glyph::RepeatAll);
        }
        if (auto slider = part<SliderPart>(L"ProgressSlider")) slider.IsEnabled(canSeek && IsSeekEnabled());
        for (bool forward : { false, true })
        {
            auto name = forward ? L"FastForwardButton" : L"RewindButton";
            auto rate = forward ? 2. : -2.;
            bool supported = ready && binding->session.IsSupportedPlaybackRateRange(rate, rate);
            bool display = forward ? IsFastForwardButtonVisible() : IsFastRewindButtonVisible();
            bool enabled = forward ? IsFastForwardEnabled() : IsFastRewindEnabled();
            using Fallback = Media::FastPlayFallbackBehaviour;
            show(name, display && (supported || FastPlayFallbackBehaviour() != Fallback::Hide),
                ready && enabled && (supported ? (forward ? manager.FastForwardBehavior() : manager.RewindBehavior()).IsEnabled() :
                    FastPlayFallbackBehaviour() == Fallback::Skip && canSeek));
            if (auto button = part<ButtonPart>(name))
            {
                double speed = binding ? binding->session.PlaybackRate() * (forward ? 1 : -1) : 1;
                UINT offset = speed == 2 ? 0 : speed == 4 ? 1 : speed == 8 ? 2 : speed == 16 ? 3 : 4;
                hstring text = forward ? media::resource(5289, L"Fast forward") : media::resource(5290, L"Rewind");
                if (offset < 4)
                {
                    text = text + L" in " + to_hstring(int(speed)) + L"X";
                    text = media::resource((forward ? 5323 : 5327) + offset, text.c_str());
                }
                label(button, text);
            }
        }
        layout_commands();
    }

    MediaTransportControls::Size MediaTransportControls::ArrangeOverride(Size const& size)
    {
        panelWidth = size.Width;
        layout_commands();
        return Control::ArrangeOverride(size);
    }

    void MediaTransportControls::layout_commands()
    {
        auto bar = part<Controls::CommandBar>(L"MediaControlsCommandBar");
        if (!bar)
        {
            if (parts) for (auto const& [name, show] : parts->visible) visible(part<Element>(name), show);
            return;
        }
        struct Entry { Element element; int order; float width; bool show; };
        std::vector<Entry> entries;
        float required{};
        for (auto const& item : bar.PrimaryCommands())
        {
            auto view = item.try_as<Element>();
            if (!view || view.try_as<Controls::AppBarSeparator>()) continue;
            auto name = view.Name();
            auto order = Controls::MediaTransportControlsHelper::GetDropoutOrder(view);
            auto key = parts->visible.find(name);
            bool show = key != parts->visible.end() ? key->second : view.Visibility() == Xaml::Visibility::Visible;
            auto& width = parts->widths[name];
            if (view.DesiredSize().Width > 0) width = view.DesiredSize().Width;
            if (!width) width = std::isfinite(view.Width()) ? float(view.Width()) : 48.f;
            entries.push_back({ view, order ? order.Value() : 0, width, show });
            if (show) required += width;
        }
        auto available = panelWidth;
        if (!Template() && visual.get()) available = std::min(panelWidth, visual.get().as<Element>().MaxWidth());
        while (required > available)
        {
            auto candidate = entries.end();
            for (auto i = entries.begin(); i != entries.end(); ++i)
                if (i->show && i->order > 0 && (candidate == entries.end() || i->order < candidate->order)) candidate = i;
            if (candidate == entries.end()) break;
            candidate->show = false;
            required -= candidate->width;
        }
        for (auto const& entry : entries) visible(entry.element, entry.show);
    }
}
