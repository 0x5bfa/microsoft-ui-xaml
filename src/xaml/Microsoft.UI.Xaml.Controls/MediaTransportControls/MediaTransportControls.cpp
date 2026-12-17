// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_MEDIACOMMANDS)
    void MediaTransportControls::menu(hstring const& name, ButtonPart const& sender)
    {
        auto binding = events;
        if (!binding || !sender) return;
        Controls::MenuFlyout menu{ nullptr };
        Element anchor{ nullptr };
        if (name == L"AudioSelectionButton")
        {
            anchor = part<Element>(L"AvailableAudioTracksMenuFlyoutTarget");
            if (anchor) menu = Primitives::FlyoutBase::GetAttachedFlyout(anchor).try_as<Controls::MenuFlyout>();
        }
        if (!menu) menu = Controls::MenuFlyout();
        menu.ShouldConstrainToRootBounds(true);
        menu.Items().Clear();
        auto add = [&](hstring text, bool selected, auto action)
        {
            Controls::MenuFlyoutItem item;
            if (selected) text = text + L" " + media::resource(5078, L"(On)");
            item.Text(text);
            item.Click([weak = get_weak(), generation = version, action](auto const&, auto const&)
            {
                auto target = weak.get();
                if (!target || generation != target->version) return;
                if (auto current = target->events) action(*current);
            });
            menu.Items().Append(item);
        };
        if (name == L"PlaybackRateButton")
        {
            auto rate = binding->session.PlaybackRate();
            std::set<double> rates{ .25, .5, 1., 1.5, 2., rate };
            for (double entry : rates)
            {
                wchar_t text[32]{};
                swprintf_s(text, L"%.2f", entry);
                add(text, entry == rate, [entry](Events& current) { current.rate(entry); });
            }
        }
        else if (name == L"CCSelectionButton" && binding->item)
        {
            auto tracks = binding->item.TimedMetadataTracks();
            int selected = -1;
            for (uint32_t i = 0; i < tracks.Size(); ++i)
                if (tracks.GetPresentationMode(i) == TrackMode::PlatformPresented) selected = int(i);
            auto choose = [](int value)
            {
                return [value](Events& current)
                {
                    auto tracks = current.item.TimedMetadataTracks();
                    for (uint32_t i = 0; i < tracks.Size(); ++i)
                        if (tracks.GetPresentationMode(i) == TrackMode::PlatformPresented && int(i) != value)
                            tracks.SetPresentationMode(i, TrackMode::Hidden);
                    if (value >= 0 && uint32_t(value) < tracks.Size()) tracks.SetPresentationMode(value, TrackMode::PlatformPresented);
                };
            };
            if (selected >= 0) add(media::resource(5099, L"Off"), false, choose(-1));
            for (uint32_t i = 0; i < tracks.Size(); ++i)
            {
                auto track = tracks.GetAt(i);
                using Kind = winrt::Windows::Media::Core::TimedMetadataKind;
                auto kind = track.TimedMetadataKind();
                if (kind == Kind::Caption || kind == Kind::Subtitle || kind == Kind::ImageSubtitle)
                    add(track_name(track.as<winrt::Windows::Media::Core::IMediaTrack>(), i), int(i) == selected, choose(int(i)));
            }
        }
        else if (binding->item)
        {
            auto tracks = binding->item.AudioTracks();
            for (uint32_t i = 0; i < tracks.Size(); ++i)
                add(track_name(tracks.GetAt(i), i), int(i) == tracks.SelectedIndex(), [i](Events& current)
                {
                    auto tracks = current.item.AudioTracks();
                    if (i < tracks.Size()) tracks.SelectedIndex(i);
                });
        }
        if (!menu.Items().Size()) return;
        if (anchor) menu.ShowAt(anchor);
        else if (auto button = sender.try_as<Controls::Button>()) button.Flyout(menu);
        else menu.ShowAt(sender);
    }

    void MediaTransportControls::cast(ButtonPart const& sender)
    {
        auto binding = events;
        if (!binding || !sender || !host()) return;
        namespace casting = winrt::Windows::Media::Casting;
        using Placement = winrt::Windows::UI::Popups::Placement;
        try
        {
            if (!binding->picker)
            {
                casting::CastingDevicePicker picker;
                if (auto window = host()->window)
                    check_hresult(picker.as<::IInitializeWithWindow>()->Initialize(window));
                picker.Filter().SupportedCastingSources().Append(binding->player.GetAsCastingSource());
                binding->selected = picker.CastingDeviceSelected(auto_revoke,
                    [weak = get_weak(), generation = version, queue = DispatcherQueue()](auto const&, auto const& args)
                    {
                        if (queue) queue.TryEnqueue([weak, generation, device = args.SelectedCastingDevice()]
                        {
                            auto target = weak.get();
                            if (!target || target->version != generation || !target->events) return;
                            auto current = target->events;
                            current->connection = device.CreateCastingConnection();
                            (void)current->connection.RequestStartCastingAsync(current->player.GetAsCastingSource());
                        });
                    });
                binding->picker = picker;
            }
            binding->picker.Show(node(sender).absolute(), Placement::Above);
        }
        catch (hresult_error const&)
        {
            sender.Visibility(Xaml::Visibility::Collapsed);
            parts->visible[L"CastButton"] = false;
        }
    }

    void MediaTransportControls::command(hstring const& name, ButtonPart const& button)
    {
        auto binding = events;
        if (!binding) return;
        using Command = media::Playback::Command;
        auto player = binding->player;
        auto session = binding->session;
        activity();
        if (name == L"PlayPauseButton" || name == L"PlayPauseButtonOnLeft")
        {
            if (playing && (session.PlaybackRate() < 0 || session.PlaybackRate() > 2)) binding->rate(1);
            else binding->command(playing ? Command::Pause : Command::Play);
        }
        else if (name == L"StopButton")
        {
            binding->command(Command::Pause);
            binding->seek({}, false);
        }
        else if (name == L"SkipForwardButton" || name == L"TimeRemainingElement")
            binding->seek(session.Position() + std::chrono::seconds(30), false);
        else if (name == L"SkipBackwardButton" || name == L"TimeElapsedElement")
            binding->seek(session.Position() - std::chrono::seconds(name == L"TimeElapsedElement" ? 30 : 10), false);
        else if (name == L"PreviousTrackButton") binding->command(Command::Previous);
        else if (name == L"NextTrackButton") binding->command(Command::Next);
        else if (name == L"FastForwardButton" || name == L"RewindButton")
        {
            bool forward = name == L"FastForwardButton";
            double rate = forward ? 2. : -2.;
            auto supported = session.IsSupportedPlaybackRateRange(rate, rate);
            binding->command(forward ? Command::Forward : Command::Rewind);
            if (!supported && FastPlayFallbackBehaviour() == Media::FastPlayFallbackBehaviour::Skip)
                binding->seek(session.Position() + std::chrono::seconds(forward ? 30 : -10), false);
        }
        else if (name == L"AudioMuteButton" || name == L"VolumeButton")
        {
            if (name == L"VolumeButton" && part<Element>(L"VerticalVolumeSlider"))
            {
                verticalVolume = !verticalVolume;
                go_to_state(verticalVolume ? L"VolumeSliderVisible" : L"VolumeSliderCollapsed", true);
                player.IsMuted(!verticalVolume);
            }
            else player.IsMuted(!player.IsMuted());
        }
        else if (name == L"RepeatButton") binding->repeat();
        else if (name == L"CastButton") cast(button);
        else if (name == L"PlaybackRateButton" || name == L"AudioTracksSelectionButton" ||
            name == L"AudioSelectionButton" || name == L"CCSelectionButton") menu(name, button);
        else if (auto owner = parent.get())
        {
            if (name == L"ZoomButton")
                owner.Stretch(owner.Stretch() == Media::Stretch::UniformToFill ? Media::Stretch::Uniform : Media::Stretch::UniformToFill);
            if (name == L"FullWindowButton") owner.IsFullWindow(!owner.IsFullWindow());
        }
    }
#elif defined(WINUI_XAML_FROM_MEDIASLIDERS_1)
    void MediaTransportControls::attach_slider(SliderPart const& slider, bool isSeek)
    {
        auto weak = get_weak();
        auto source = make_weak(slider);
        parts->values.push_back(slider.ValueChanged(auto_revoke, [weak, isSeek, source](auto const&, auto const&)
        {
            auto target = weak.get();
            auto part = source.get();
            if (!target || target->updating || !part) return;
            if (isSeek) target->seek(part.Value());
            else target->volume(part);
        }));
        if (!isSeek)
        {
            slider_label(slider, media::resource(5263, L"Volume"));
            parts->wheels.push_back(slider.PointerWheelChanged(auto_revoke, [source](auto const&, Input::PointerRoutedEventArgs const& args)
            {
                auto part = source.get();
                if (!part || !part.IsEnabled()) return;
                auto delta = args.GetCurrentPoint(part).Properties().MouseWheelDelta();
                part.Value(std::clamp(part.Value() + 2. * delta / WHEEL_DELTA, part.Minimum(), part.Maximum()));
                args.Handled(true);
            }));
            return;
        }

        slider_label(slider, media::resource(5261, L"Seek"));
        node(slider).peer.set(make_self<Automation::Peers::implementation::SeekSliderAutomationPeer>(
            slider, [source, state = position] { return selected_time(source.get(), state->duration, state->current); }).as<Peer>());
        auto engagement = Controls::Control::IsFocusEngagedProperty();
        auto token = slider.RegisterPropertyChangedCallback(engagement, [weak](Xaml::DependencyObject const& control, auto const&)
        {
            if (auto target = weak.get()) target->scrub(control.as<SliderPart>().IsFocusEngaged());
        });
        parts->remove.push_back([source, engagement, token]
        {
            if (auto part = source.get()) part.UnregisterPropertyChangedCallback(engagement, token);
        });
        auto hook = [&](std::wstring_view name, bool start)
        {
            Input::PointerEventHandler handler{ [weak, start](auto const&, auto const&)
            {
                if (auto target = weak.get()) target->scrub(start);
            } };
            auto eventToken = node(slider).AddEvent(name, handler, true);
            parts->remove.push_back([source, name, eventToken]
            {
                if (auto part = source.get()) node(part).RemoveEvent(name, eventToken);
            });
        };
        hook(L"Microsoft.UI.Xaml.UIElement.PointerPressed", true);
        hook(L"Microsoft.UI.Xaml.UIElement.PointerReleased", false);
        hook(L"Microsoft.UI.Xaml.UIElement.PointerCaptureLost", false);
        hook(L"Microsoft.UI.Xaml.UIElement.PointerCanceled", false);
        slider.ApplyTemplate();
    }

    void MediaTransportControls::scrub(bool start)
    {
        auto binding = events;
        if (!binding || start == scrubbing) return;
        auto slider = part<SliderPart>(L"ProgressSlider");
        if (start)
        {
            if (audioOnly || !slider || !slider.IsEnabled() || !IsSeekEnabled() ||
                position->duration.count() <= 0 || position->duration == Time::max()) return;
            auto previous = binding->session.PlaybackRate();
            binding->session.PlaybackRate(0);
            binding->scrubRate = previous;
            scrubbing = true;
            if (tick) tick.Stop();
            thumbnail(slider);
        }
        else
        {
            scrubbing = false;
            binding->end_scrub();
            if (slider) slider.IsThumbToolTipEnabled(false);
            ++preview;
            if (tick && shown && playing) tick.Start();
        }
        schedule_hide();
    }

    void MediaTransportControls::seek(double value)
    {
        auto binding = events;
        auto slider = part<SliderPart>(L"ProgressSlider");
        if (!binding || !slider || !slider.IsEnabled() || slider.Maximum() <= slider.Minimum()) return;
        auto time = selected_time(slider, position->duration, position->current);
        if (position->duration == Time::max() || !position->duration.count())
        {
            auto ranges = binding->session.GetSeekableRanges();
            if (!ranges.Size()) return;
            auto range = ranges.GetAt(ranges.Size() - 1);
            time = range.Start + Time{ int64_t((range.End - range.Start).count() *
                (value - slider.Minimum()) / (slider.Maximum() - slider.Minimum())) };
        }
        position->current = time;
        binding->seek(time, true);
        thumbnail(slider);
    }
#elif defined(WINUI_XAML_FROM_MEDIASLIDERS_2)
    void MediaTransportControls::thumbnail(SliderPart const& slider)
    {
        constexpr auto event = L"Microsoft.UI.Xaml.Controls.MediaTransportControls.ThumbnailRequested";
        if (!has_handler(event)) return;
        slider.IsThumbToolTipEnabled(true);
        auto find = [&](hstring const& name) -> Object
        {
            if (auto value = slider_part(slider, name)) return value;
            if (auto thumb = slider_part(slider, L"HorizontalThumb").try_as<Element>())
                if (auto tip = Controls::ToolTipService::GetToolTip(thumb).try_as<Controls::ToolTip>())
                {
                    if (!slider.Template() && tip.Content().try_as<Controls::TextBlock>())
                    {
                        Controls::StackPanel panel;
                        Controls::Image image;
                        image.Name(L"ThumbnailImage");
                        image.MaxWidth(240);
                        image.MaxHeight(135);
                        panel.Children().Append(image);
                        Controls::TextBlock time;
                        time.Name(L"TimeElapsedPreview");
                        panel.Children().Append(time);
                        tip.Content(panel);
                    }
                    if (auto content = tip.Content().try_as<Element>())
                        return get_self<Xaml::implementation::FrameworkElement>(content)->find_in_scope(name);
                }
            return nullptr;
        };
        if (auto text = find(L"TimeElapsedPreview").try_as<Controls::TextBlock>())
            text.Text(display_time(position->current.count() / 10000000));
        weak_ref<Controls::Image> image = find(L"ThumbnailImage").try_as<Controls::Image>();
        using Args = Media::MediaTransportControlsThumbnailRequestedEventArgs;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::MediaTransportControls, Args>;
        auto args = make_self<Media::implementation::MediaTransportControlsThumbnailRequestedEventArgs>(
            [weak = get_weak(), queue = DispatcherQueue(), image, request = ++preview](streams::IInputStream const& stream)
            {
                if (queue) queue.TryEnqueue([weak, image, stream, request]
                {
                    if (auto owner = weak.get(); owner && owner->preview == request && image.get())
                        load_thumbnail(weak, stream, image, [request](MediaTransportControls& target) { return target.preview == request; });
                });
            });
        raise<Handler>(event, self().as<Controls::MediaTransportControls>(), args.as<Args>());
        args->finish_dispatch();
    }

    void MediaTransportControls::update_position()
    {
        auto binding = events;
        if (!parts || scrubbing) return;
        struct Restore { bool& value; bool before; ~Restore() { value = before; } } restore{ updating, updating };
        updating = true;
        double download{}, buffered{};
        try
        {
            if (binding)
            {
                auto session = binding->session;
                position->current = session.Position();
                position->duration = session.NaturalDuration();
                download = session.DownloadProgress();
                buffered = session.BufferingProgress();
            }
        }
        catch (hresult_error const&)
        {
            if (tick) tick.Stop();
            *position = {};
        }
        bool live = position->duration.count() <= 0 || position->duration == Time::max();
        if (auto slider = part<SliderPart>(L"ProgressSlider"))
        {
            double ratio = live ? 0 : double(position->current.count()) / position->duration.count();
            slider.Value(slider.Minimum() + std::clamp(ratio, 0., 1.) * (slider.Maximum() - slider.Minimum()));
            if (auto bar = slider_part(slider, L"DownloadProgressIndicator").try_as<Primitives::RangeBase>())
            {
                if (Automation::AutomationProperties::GetName(bar).empty())
                    slider_label(bar, media::resource(5259, L"Download Progress"));
                bar.Value(download * 100);
            }
        }
        if (auto bar = part<Primitives::RangeBase>(L"BufferingProgressBar")) bar.Value(buffered * 100);

        // Truncate elapsed and duration first so both readouts change together.
        auto elapsed = position->current.count() / 10000000;
        auto remaining = position->duration.count() / 10000000 - elapsed;
        auto display = [&](hstring const& name, hstring const& value, hstring title)
        {
            auto view = part<Element>(name);
            if (auto text = view.try_as<Controls::TextBlock>())
            {
                text.Text(value);
                if (!playing) title = title + L" " + value;
            }
            else if (auto button = view.try_as<Controls::ContentControl>()) button.Content(box_value(value));
            if (view) Automation::AutomationProperties::SetName(view, title);
        };
        display(L"TimeElapsedElement", display_time(elapsed), media::resource(5254, L"Time elapsed"));
        display(L"TimeRemainingElement", live ? hstring{} : display_time(remaining), media::resource(5256, L"Time remaining"));
    }

    void MediaTransportControls::volume(SliderPart const& slider)
    {
        auto binding = events;
        if (!binding || !IsVolumeEnabled() || slider.Maximum() <= slider.Minimum()) return;
        auto level = (slider.Value() - slider.Minimum()) / (slider.Maximum() - slider.Minimum());
        binding->player.Volume(level);
        binding->player.IsMuted(level == 0);
    }

    void MediaTransportControls::update_volume()
    {
        auto binding = events;
        bool muted = binding && binding->player.IsMuted();
        auto level = binding ? binding->player.Volume() : 0.;
        go_to_state(muted ? L"MuteState" : L"VolumeState", false);
        for (auto name : { L"VolumeSlider", L"HorizontalVolumeSlider", L"VerticalVolumeSlider" })
            if (auto slider = part<SliderPart>(name))
            {
                slider.IsEnabled(binding && IsVolumeEnabled());
                slider.Value(slider.Minimum() + level * (slider.Maximum() - slider.Minimum()));
            }
        if (auto value = part<Controls::TextBlock>(L"VolumeValue")) value.Text(to_hstring(int(std::round(level * 100))));
        if (auto mute = part<ButtonPart>(L"AudioMuteButton"))
            slider_label(mute, muted ? media::resource(5342, L"Unmute") : media::resource(5262, L"Mute"));
        if (!Template())
            for (auto name : { L"VolumeMuteButton", L"AudioMuteButton" })
                if (auto button = part<Controls::AppBarButton>(name))
                    button.Icon().as<Controls::SymbolIcon>().Symbol(muted ? Controls::Symbol::Mute : Controls::Symbol::Volume);
    }
#elif defined(WINUI_XAML_FROM_MEDIATEMPLATE)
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
#else
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.h"
#include "MediaParts.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/MediaTransportControlsAutomationPeer/MediaTransportControlsAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using media::State;

    MediaTransportControls::MediaTransportControls() : position(std::make_shared<Position>()) {}

    MediaTransportControls::~MediaTransportControls()
    {
        if (timeout) timeout.Stop();
        if (tick) tick.Stop();
    }

    MediaTransportControls::Object MediaTransportControls::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return Control::initial(key);
    }

    MediaTransportControls::Peer MediaTransportControls::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::MediaTransportControlsAutomationPeer>(
            self().as<Controls::MediaTransportControls>());
    }

    void MediaTransportControls::attach(Controls::MediaPlayerElement const& value)
    {
        auto player = value ? value.MediaPlayer() : nullptr;
        if (value == parent.get() && (events ? events->player : nullptr) == player)
        {
            update_state(false);
            return;
        }
        parent = value;
        connect_player();
    }

    void MediaTransportControls::changing_root(bool live)
    {
        suspended = !live;
        connect_player();
    }

    void MediaTransportControls::reset_parts()
    {
        parts.reset();
        connect_player();
    }

    void MediaTransportControls::connect_player()
    {
        auto generation = ++version;
        ++preview;
        if (tick) tick.Stop();
        if (timeout) timeout.Stop();
        events.reset();
        *position = {};
        error = {};
        playing = buffering = audioOnly = scrubbing = over = pressed = focused = false;
        shown = true;
        auto owner = parent.get();
        if (!parts || suspended || !owner || !owner.MediaPlayer())
        {
            if (parts) update_state(false);
            return;
        }

        auto queue = DispatcherQueue();
        auto post = [weak = get_weak(), queue, generation](auto action)
        {
            if (queue) queue.TryEnqueue([weak, generation, action]
            {
                auto target = weak.get();
                if (!target || target->version != generation) return;
                try { action(*target); }
                catch (hresult_error const& e)
                {
                    if (e.code() != E_ABORT && e.code() != RO_E_CLOSED) throw;
                }
            });
        };
        auto notify = [post](media::Playback::Change change)
        {
            post([change](MediaTransportControls& target)
            {
                if (change == media::Playback::Change::Source) target.connect_player();
                else target.sync();
            });
        };

        auto binding = std::make_shared<Events>(owner.MediaPlayer(), notify);
        auto session = binding->session;
        if (!session) return update_state(false);
        auto player = binding->player;
        auto refresh = [post](auto const&, auto const&)
        {
            post([](MediaTransportControls& target) { target.sync(); });
        };
        auto update = [post](auto const&, auto const&)
        {
            post([](MediaTransportControls& target) { target.update_position(); });
        };
        auto failure = [post](int code)
        {
            post([code](MediaTransportControls& target)
            {
                bool audio = target.events->audio_only();
                static constexpr UINT videoIds[]{ 5349, 5350, 5352, 5353, 5354 };
                static constexpr wchar_t const* videoErrors[]{ L"Error: Video playback was aborted",
                    L"Network Error: Unable to retrieve video", L"Error: Video could not be decoded",
                    L"Error: Unsupported video type or invalid file path", L"Error: An unknown error occurred" };
                static constexpr wchar_t const* audioErrors[]{ L"Error: Audio playback was aborted",
                    L"Network Error: Unable to retrieve audio", L"Error: Audio could not be decoded",
                    L"Error: Unsupported audio type or invalid file path", L"Error: An unknown error occurred" };
                target.error = media::resource(audio && code < 4 ? 5355 + code : videoIds[code],
                    audio ? audioErrors[code] : videoErrors[code]);
                target.Show();
                target.sync();
            });
        };
        binding->volume = player.VolumeChanged(auto_revoke, refresh);
        binding->muted = player.IsMutedChanged(auto_revoke, refresh);
        binding->failed = player.MediaFailed(auto_revoke, [failure](auto const&, auto const& args)
        {
            using Error = media::playback::MediaPlayerError;
            auto code = args.Error();
            failure(code == Error::Aborted ? 0 : code == Error::NetworkError ? 1 : code == Error::DecodingError ? 2 :
                code == Error::SourceNotSupported ? 3 : 4);
        });
        binding->ended = player.MediaEnded(auto_revoke, refresh);
        binding->duration = session.NaturalDurationChanged(auto_revoke, refresh);
        binding->rateChanged = session.PlaybackRateChanged(auto_revoke, refresh);
        binding->seekDone = session.SeekCompleted(auto_revoke, update);
        binding->buffering = session.BufferingProgressChanged(auto_revoke, update);
        binding->download = session.DownloadProgressChanged(auto_revoke, update);
        if (auto item = binding->item)
        {
            binding->audio = item.AudioTracksChanged(auto_revoke, refresh);
            binding->tracks = item.TimedMetadataTracksChanged(auto_revoke, refresh);
            binding->modes = item.TimedMetadataTracks().PresentationModeChanged(auto_revoke, refresh);
        }
        if (auto list = binding->list)
        {
            binding->itemFailed = list.ItemFailed(auto_revoke, [failure](auto const&, auto const& args)
            {
                using Error = media::playback::MediaPlaybackItemErrorCode;
                auto code = args.Error().ErrorCode();
                failure(code == Error::Aborted ? 0 : code == Error::NetworkError ? 1 : code == Error::DecodeError ? 2 :
                    code == Error::SourceNotSupportedError ? 3 : 4);
            });
        }
        auto manager = player.CommandManager();
        for (auto const& behavior : { manager.PlayBehavior(), manager.PauseBehavior(), manager.NextBehavior(),
            manager.PreviousBehavior(), manager.FastForwardBehavior(), manager.RewindBehavior(),
            manager.RateBehavior(), manager.PositionBehavior(), manager.AutoRepeatModeBehavior() })
            binding->behaviors.push_back(behavior.IsEnabledChanged(auto_revoke, refresh));

        if (!tick && queue)
        {
            tick = queue.CreateTimer();
            tick.Interval(std::chrono::milliseconds(250));
            tick.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto target = weak.get()) target->update_position();
            });
        }
        events = std::move(binding);
        sync(false);
    }

    void MediaTransportControls::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) reset_parts();
        Control::replaced(key, old, next);
        if (&key == &ShowAndHideAutomaticallyDescriptor)
        {
            if (ShowAndHideAutomatically()) schedule_hide();
            else Show();
        }
        if (key.owner == L"Microsoft.UI.Xaml.Controls.MediaTransportControls" || &key == &IsEnabledDescriptor)
            update_state(true);
    }

    void MediaTransportControls::sync(bool transition)
    {
        auto binding = events;
        if (!binding) return;
        auto state = binding->session.PlaybackState();
        bool previous = playing;
        bool previousBuffering = buffering;
        bool previousAudio = audioOnly;
        audioOnly = binding->audio_only();
        buffering = state == State::Buffering;
        if (!buffering) playing = state == State::Playing;
        if (playing) binding->position.revoke();
        else if (!binding->position)
        {
            binding->position = binding->session.PositionChanged(auto_revoke,
                [weak = get_weak(), queue = DispatcherQueue(), generation = version](auto const&, auto const&)
                {
                    if (queue) queue.TryEnqueue([weak, generation]
                    {
                        if (auto target = weak.get(); target && generation == target->version) target->update_position();
                    });
                });
        }
        if ((!playing || buffering || audioOnly) && !scrubbing) shown = true;
        if (previous != playing || previousBuffering != buffering || previousAudio != audioOnly || !transition)
            schedule_hide();
        update_state(transition);
    }

    void MediaTransportControls::schedule_hide()
    {
        if (timeout) timeout.Stop();
        if (!shown || !playing || buffering || audioOnly || !ShowAndHideAutomatically() ||
            over || pressed || focused || scrubbing || !error.empty()) return;
        if (!timeout)
        {
            auto queue = DispatcherQueue();
            if (!queue) return;
            timeout = queue.CreateTimer();
            timeout.Interval(std::chrono::seconds(3));
            timeout.IsRepeating(false);
            timeout.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto target = weak.get())
                {
                    if (!target->parts) return;
                    for (auto const& [name, part] : target->parts->named)
                        if (auto button = part.get().try_as<Controls::Button>(); button && button.Flyout() &&
                            button.Flyout().IsOpen()) return target->schedule_hide();
                    target->Hide();
                }
            });
        }
        timeout.Start();
    }

    void MediaTransportControls::set_shown(bool value)
    {
        auto changed = shown != value;
        shown = value;
        schedule_hide();
        if (changed)
        {
            update_state(true);
            InvalidateMeasure(); // The caption area excludes the visible control panel.
        }
    }

    void MediaTransportControls::Show() { tracking.check_thread(); set_shown(true); }
    void MediaTransportControls::Hide() { tracking.check_thread(); set_shown(false); }
    void MediaTransportControls::activity() { if (ShowAndHideAutomatically()) Show(); }
    void MediaTransportControls::toggle() { if (ShowAndHideAutomatically()) set_shown(!shown); }

    double MediaTransportControls::panel_height()
    {
        if (!shown || !parts || Visibility() != Xaml::Visibility::Visible) return 0;
        auto panel = part<Element>(L"ControlPanelGrid");
        return panel ? panel.ActualHeight() : 0;
    }

    void MediaTransportControls::track_panel(Input::PointerRoutedEventArgs const& args)
    {
        over = false;
        auto panel = part<Element>(L"ControlPanelGrid");
        if (!panel || args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch) return;
        auto point = args.GetCurrentPoint(panel).Position();
        over = point.X >= 0 && point.Y >= 0 && point.X < panel.ActualWidth() && point.Y < panel.ActualHeight();
    }

    void MediaTransportControls::OnPointerMoved(Input::PointerRoutedEventArgs const& args)
    {
        track_panel(args);
        activity();
    }

    void MediaTransportControls::OnPointerEntered(Input::PointerRoutedEventArgs const& args) { OnPointerMoved(args); }

    void MediaTransportControls::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        over = pressed = false;
        schedule_hide();
    }

    void MediaTransportControls::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        pressed = true;
        track_panel(args);
        activity();
    }

    void MediaTransportControls::OnPointerReleased(Input::PointerRoutedEventArgs const& args)
    {
        // A captured button can release above the video without an intervening exit.
        pressed = false;
        track_panel(args);
        schedule_hide();
    }

    void MediaTransportControls::OnPointerCanceled(Input::PointerRoutedEventArgs const& args) { OnPointerReleased(args); }
    void MediaTransportControls::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& args) { OnPointerReleased(args); }

    void MediaTransportControls::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        auto from = args.OriginalSource().try_as<Visual>();
        focused = from && from.FocusState() != Xaml::FocusState::Pointer;
        if (focused && (from == part<Element>(L"VerticalVolumeSlider") || from == part<Element>(L"VolumeButton")))
            verticalVolume = true;
        activity();
    }

    void MediaTransportControls::OnLostFocus(Xaml::RoutedEventArgs const&) { focused = false; schedule_hide(); }

    void MediaTransportControls::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled()) return;
        activity();
        if (args.Key() == mux::runtime::Key::Space && events)
        {
            command(L"PlayPauseButton", nullptr);
            args.Handled(true);
        }
    }

    bool MediaTransportControls::DefaultIsVolumeEnabled() { return true; }

    bool MediaTransportControls::DefaultIsVolumeButtonVisible() { return true; }

    bool MediaTransportControls::DefaultIsZoomEnabled() { return true; }

    bool MediaTransportControls::DefaultIsZoomButtonVisible() { return true; }

    bool MediaTransportControls::DefaultIsSeekBarVisible() { return true; }

    bool MediaTransportControls::DefaultIsSeekEnabled() { return true; }

    bool MediaTransportControls::DefaultShowAndHideAutomatically() { return true; }
}
#endif
