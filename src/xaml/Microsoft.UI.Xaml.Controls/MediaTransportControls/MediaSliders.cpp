// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.h"
#include "MediaParts.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SliderAutomationPeer/SliderAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Media/MediaTransportControlsThumbnailRequestedEventArgs/MediaTransportControlsThumbnailRequestedEventArgs.h"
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

#define WINUI_XAML_FROM_MEDIASLIDERS_1
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.cpp"
#undef WINUI_XAML_FROM_MEDIASLIDERS_1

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

#define WINUI_XAML_FROM_MEDIASLIDERS_2
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.cpp"
#undef WINUI_XAML_FROM_MEDIASLIDERS_2
}
