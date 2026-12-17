// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        using Point = mux::runtime::Point;
        using Rect = mux::runtime::Rect;
        using Pixel = winrt::Windows::Graphics::PointInt32;
        using Pixels = winrt::Windows::Graphics::RectInt32;
        using Converter = UI::Content::ContentCoordinateConverter;

        // Preserve the island transform, including rotation and the requested
        // rounding mode. The host overrides only the physical screen origin.
        struct OffsetConverter : implements<OffsetConverter, UI::Content::IContentCoordinateConverter>
        {
            OffsetConverter(Converter const& converter, Pixel origin) : inner(converter), offset(origin) {}
            hstring GetRuntimeClassName() const override { return hstring(name_of<Converter>()); }

            template<class T> T translate(T value, Pixel actual, int sign)
            {
                auto shift = [sign](int32_t n, int32_t target, int32_t from)
                {
                    auto result = int64_t(n) + sign * (int64_t(target) - from);
                    if (result < INT_MIN || result > INT_MAX) throw hresult_out_of_bounds();
                    return int32_t(result);
                };
                value.X = shift(value.X, offset.X, actual.X);
                value.Y = shift(value.Y, offset.Y, actual.Y);
                return value;
            }

            Pixel ConvertLocalToScreen(Point value)
            {
                return translate(inner.ConvertLocalToScreen(value), inner.ConvertLocalToScreen(Point{}), 1);
            }

            Pixels ConvertLocalToScreen(Rect value)
            {
                return translate(inner.ConvertLocalToScreen(value), inner.ConvertLocalToScreen(Point{}), 1);
            }

            com_array<Pixel> adjust(com_array<Pixel> values)
            {
                auto actual = inner.ConvertLocalToScreen(Point{});
                for (auto& value : values) value = translate(value, actual, 1);
                return values;
            }

            com_array<Pixel> ConvertLocalToScreen(array_view<Point const> values)
            {
                return adjust(inner.ConvertLocalToScreen(values));
            }

            com_array<Pixel> ConvertLocalToScreen(array_view<Point const> values, UI::Content::ContentCoordinateRoundingMode mode)
            {
                return adjust(inner.ConvertLocalToScreen(values, mode));
            }

            Point ConvertScreenToLocal(Pixel value)
            {
                return inner.ConvertScreenToLocal(translate(value, inner.ConvertLocalToScreen(Point{}), -1));
            }

            Rect ConvertScreenToLocal(Pixels value)
            {
                return inner.ConvertScreenToLocal(translate(value, inner.ConvertLocalToScreen(Point{}), -1));
            }

            com_array<Point> ConvertScreenToLocal(array_view<Pixel const> values)
            {
                auto actual = inner.ConvertLocalToScreen(Point{});
                com_array<Pixel> adjusted(values.size());
                std::transform(values.begin(), values.end(), adjusted.begin(),
                    [&](Pixel value) { return translate(value, actual, -1); });
                return inner.ConvertScreenToLocal(adjusted);
            }

            Converter inner;
            Pixel offset;
        };
    }

    Xaml::UIElement XamlRoot::Content()
    {
        check_thread();
        if (auto chrome = content.try_as<Xaml::WindowChrome>())
            return chrome.Content().try_as<Xaml::UIElement>();
        return content;
    }

    UI::Content::ContentCoordinateConverter XamlRoot::CoordinateConverter()
    {
        if (!ContentIsland()) return nullptr;
        auto converter = island.CoordinateConverter();
        if (!screenOrigin || !converter) return converter;
        return make<OffsetConverter>(converter, *screenOrigin).as<Converter>();
    }

    mux::runtime::Rect XamlRoot::popup_area(mux::runtime::Point target)
    {
        if (ContentIsland() && island.IsConnected())
        {
            auto converter = CoordinateConverter();
            if (!converter) return { 0, 0, size.Width, size.Height };
            auto screen = converter.ConvertLocalToScreen(target);
            MONITORINFO monitor{ sizeof(monitor) };
            if (GetMonitorInfoW(MonitorFromPoint({ screen.X, screen.Y }, MONITOR_DEFAULTTONEAREST), &monitor))
            {
                auto owner = source.get();
                auto area = !owner || owner.ShouldConstrainPopupsToWorkArea() ? monitor.rcWork : monitor.rcMonitor;
                return converter.ConvertScreenToLocal(Pixels{ area.left, area.top, area.right - area.left, area.bottom - area.top });
            }
        }
        return { 0, 0, size.Width, size.Height };
    }

    void XamlRoot::check_thread() const
    {
        if (thread != GetCurrentThreadId()) throw hresult_wrong_thread();
    }

    XamlRoot::Dimensions XamlRoot::Size() { check_thread(); return size; }

    double XamlRoot::RasterizationScale() { check_thread(); return scale; }

    bool XamlRoot::IsHostVisible()
    {
        check_thread();
        if (!host || host->closing) return false;
        if (island) return !island.IsClosed() && island.IsConnected() && island.IsSiteVisible();
        return !host->window || IsWindowVisible(host->window);
    }

    event_token XamlRoot::Changed(Handler const& handler) { check_thread(); return changed.add(handler); }

    void XamlRoot::Changed(event_token const& token) noexcept { changed.remove(token); }

    UI::Content::ContentIslandEnvironment XamlRoot::ContentIslandEnvironment() { return ContentIsland() ? island.Environment() : nullptr; }

    UI::Content::ContentIsland XamlRoot::ContentIsland()
    {
        check_thread();
        return island && !island.IsClosed() ? island : nullptr;
    }
}
