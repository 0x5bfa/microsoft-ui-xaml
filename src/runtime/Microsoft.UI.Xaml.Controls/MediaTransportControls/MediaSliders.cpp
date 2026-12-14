// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.mux.h"
#include "MediaParts.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SliderAutomationPeer/SliderAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/MediaTransportControlsThumbnailRequestedEventArgs/MediaTransportControlsThumbnailRequestedEventArgs.mux.h"
#include <winrt/Windows.Media.h>

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    // Retain the slider's numeric range provider. Value additionally speaks
    // the selected time before an asynchronous seek completes.
    struct SeekSliderAutomationPeer : implements<SeekSliderAutomationPeer,
        Automation::Provider::IValueProvider, SliderAutomationPeer, no_module_lock>
    {
        using Time = mux::runtime::media::Time;
        explicit SeekSliderAutomationPeer(Controls::Slider const& slider, std::function<Time()> read) :
            position(std::move(read)) { owner = slider; }

        hstring GetClassNameCore() override { return L"SeekSliderAutomationPeer"; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
            return SliderAutomationPeer::GetPatternCore(pattern);
        }
        hstring Value() { return mux::runtime::media::position_text(position()); }
        void SetValue(hstring const&) { throw hresult_error(HRESULT(0x80131509)); }
        std::function<Time()> position;
    };
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using TimeSpan = media::Time;
    namespace streams = winrt::Windows::Storage::Streams;

    static hstring display_time(int64_t seconds)
    {
        seconds = std::max<int64_t>(0, seconds) % 86400;
        wchar_t text[16]{};
        auto hours = int(seconds / 3600), minutes = int(seconds / 60 % 60), rest = int(seconds % 60);
        SYSTEMTIME value{};
        value.wHour = WORD(hours);
        value.wMinute = WORD(minutes);
        value.wSecond = WORD(rest);
        if (!GetTimeFormatW(LOCALE_USER_DEFAULT, TIME_NOTIMEMARKER | TIME_FORCE24HOURFORMAT,
            &value, nullptr, text, int(std::size(text))))
            swprintf_s(text, L"%02d:%02d:%02d", hours, minutes, rest);
        return hstring(text);
    }

    static TimeSpan selected_time(Controls::Slider const& slider, TimeSpan duration, TimeSpan current)
    {
        if (!slider || !duration.count() || duration == TimeSpan::max() || slider.Maximum() <= slider.Minimum()) return current;
        double fraction = (slider.Value() - slider.Minimum()) / (slider.Maximum() - slider.Minimum());
        return fraction >= 1 ? duration : TimeSpan{ int64_t(duration.count() * std::max(0., fraction)) };
    }

    static void slider_label(Xaml::FrameworkElement const& element, hstring const& name)
    {
        Automation::AutomationProperties::SetName(element, name);
        Controls::ToolTipService::SetToolTip(element, box_value(name));
    }

    static Xaml::DependencyObject slider_part(Controls::Slider const& slider, hstring const& name)
    {
        return get_self<Control>(slider.as<Controls::Control>())->GetTemplateChild(name);
    }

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

    static fire_and_forget load_thumbnail(weak_ref<MediaTransportControls> weak, streams::IInputStream input,
        weak_ref<Controls::Image> image, std::function<bool(MediaTransportControls&)> current)
    {
        try
        {
            auto stream = input.try_as<streams::IRandomAccessStream>();
            if (!stream)
            {
                streams::InMemoryRandomAccessStream copy;
                co_await streams::RandomAccessStream::CopyAsync(input, copy.GetOutputStreamAt(0));
                copy.Seek(0);
                stream = copy;
            }
            Media::Imaging::BitmapImage bitmap;
            co_await bitmap.SetSourceAsync(stream);
            auto target = weak.get();
            auto element = image.get();
            if (target && current(*target) && element) element.Source(bitmap);
        }
        catch (hresult_error const&) {} // An invalid preview does not stop playback.
    }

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
}
