// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Timeline/Timeline.h"
#include "ThemeTimelines.h"

#pragma comment(lib, "uxtheme.lib")

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation::transitions
{
    struct Theme
    {
        HTHEME animations{ OpenThemeData(nullptr, L"Animations") };
        HTHEME timing{ OpenThemeData(nullptr, L"timingfunction") };
        ~Theme()
        {
            if (timing) CloseThemeData(timing);
            if (animations) CloseThemeData(animations);
        }

        template<class T> T property(int story, int target, TA_PROPERTY key) const
        {
            T value{};
            DWORD size{};
            if (animations && SUCCEEDED(GetThemeAnimationProperty(animations, story, target,
                key, &value, sizeof(value), &size))) return value;
            return {};
        }

        Curve curve(DWORD id) const
        {
            TA_CUBIC_BEZIER b{};
            DWORD size{};
            if (timing && SUCCEEDED(GetThemeTimingFunction(timing, id,
                reinterpret_cast<TA_TIMINGFUNCTION*>(&b), sizeof(b), &size)) &&
                b.header.eTimingFunctionType == TTFT_CUBIC_BEZIER)
                return { { b.rX0, b.rY0 }, { b.rX1, b.rY1 } };
            return { { 0, 0 }, { 1, 1 } };
        }
    };

    Tracks::Tracks(Element const& element, Rect const& area) : bounds(area)
    {
        Board::SetTarget(board, element);
    }

    void Tracks::append(Boards const& result) const
    {
        if (board.Children().Size()) result.Append(board);
    }

    void Tracks::key(std::wstring_view path, double value, int64_t ms, std::optional<Curve> curve, int64_t firstStart)
    {
        auto [entry, fresh] = properties.try_emplace(path);
        auto& animation = entry->second;
        if (fresh)
        {
            Board::SetTargetProperty(animation, hstring(path));
            // A theme segment without an explicit initial value samples the
            // target at its start time. The preceding delay is not part of
            // the interpolation interval. Later keys share this time origin.
            if (firstStart) animation.BeginTime(Span{ firstStart * 10000 });
            animation.EnableDependentAnimation(true);
            board.Children().Append(animation);
        }
        Animation::DoubleKeyFrame frame{ nullptr };
        if (!curve) frame = Animation::DiscreteDoubleKeyFrame();
        else if (curve->first.X == curve->first.Y && curve->second.X == curve->second.Y)
            frame = Animation::LinearDoubleKeyFrame();
        else
        {
            Animation::KeySpline spline;
            spline.ControlPoint1(curve->first);
            spline.ControlPoint2(curve->second);
            Animation::SplineDoubleKeyFrame key;
            key.KeySpline(spline);
            frame = key;
        }
        frame.Value(value);
        auto start = animation.BeginTime();
        auto offset = start ? start.Value() : Span{};
        frame.KeyTime(Animation::KeyTime{ Span{ ms * 10000 } - offset });
        animation.KeyFrames().Append(frame);
    }

    void Tracks::ease(std::wstring_view path, double value, int64_t ms, Animation::EasingFunctionBase const& easing)
    {
        Animation::EasingDoubleKeyFrame frame;
        frame.KeyTime(Animation::KeyTime{ Span{ ms * 10000 } });
        frame.Value(value);
        frame.EasingFunction(easing);
        properties.at(path).KeyFrames().Append(frame);
    }

    void Tracks::segment(std::wstring_view path, double from, double to, int64_t start, int64_t duration, Curve curve)
    {
        if (start && !properties.contains(path)) key(path, from, 0);
        key(path, from, start);
        key(path, to, start + duration, curve);
    }

    void Tracks::theme(int story, int target, Point from, Point to, bool clip, int64_t delay,
        std::optional<double> initialOpacity)
    {
        Theme theme;
        auto count = theme.property<DWORD>(story, target, TAP_TRANSFORMCOUNT);
        for (DWORD i = 0; i < count; ++i)
        {
            // UxTheme writes a variable-length record. TA_TRANSFORM_CLIP
            // covers the largest transform in the public animation schema.
            union { TA_TRANSFORM header; TA_TRANSFORM_2D pair; TA_TRANSFORM_OPACITY alpha; TA_TRANSFORM_CLIP clip; } data{};
            DWORD size{};
            check_hresult(GetThemeAnimationTransform(theme.animations, story, target, i, &data.header, sizeof(data), &size));
            auto const& p = data.header;
            auto easing = theme.curve(p.dwTimingFunctionId);
            auto start = delay + p.dwStartTime;
            auto duration = p.dwDurationTime;
            bool initial = (p.eFlags & TATF_HASINITIALVALUES) != 0;
            switch (p.eTransformType)
            {
            case TATT_TRANSLATE_2D:
                segment(clip ? clipX : x, from.X, to.X, start, duration, easing);
                segment(clip ? clipY : y, from.Y, to.Y, start, duration, easing);
                break;
            case TATT_CLIP:
            case TATT_SCALE_2D:
            {
                // XAML's clip track is a relative scale about the theme's
                // normalized origin. CompositeTransform centers are in DIPs.
                auto const& pair = data.pair;
                bool crop = p.eTransformType == TATT_CLIP;
                if ((p.eFlags & TATF_HASORIGINVALUES) && !properties.contains(crop ? clipCx : cx))
                {
                    key(crop ? clipCx : cx, pair.rOriginX * bounds.Width, 0);
                    key(crop ? clipCy : cy, pair.rOriginY * bounds.Height, 0);
                }
                auto scale = [&](std::wstring_view property, double first, double last)
                {
                    if (initial) segment(property, first, last, start, duration, easing);
                    else key(property, last, start + duration, easing, start);
                };
                scale(crop ? clipSx : sx, pair.rInitialX, pair.rX);
                scale(crop ? clipSy : sy, pair.rInitialY, pair.rY);
                break;
            }
            case TATT_OPACITY:
                if (initial || initialOpacity)
                    segment(opacity, initialOpacity.value_or(data.alpha.rInitialOpacity), data.alpha.rOpacity, start, duration, easing);
                else key(opacity, data.alpha.rOpacity, start + duration, easing, start);
                break;
            }
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
#define WINUI_XAML_FROM_THEMETIMELINES
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.cpp"
#undef WINUI_XAML_FROM_THEMETIMELINES
}
