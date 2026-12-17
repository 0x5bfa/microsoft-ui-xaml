// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "media/animation/ColorAnimation/ColorAnimation.h"
#include "media/animation/ColorAnimationUsingKeyFrames/ColorAnimationUsingKeyFrames.h"
#include "media/animation/DoubleAnimation/DoubleAnimation.h"
#include "media/animation/DoubleAnimationUsingKeyFrames/DoubleAnimationUsingKeyFrames.h"
#include "Media.Animation.DoubleKeyFrame.mux.g.h"
#include "media/animation/KeySpline/KeySpline.h"
#include "media/animation/ObjectAnimationUsingKeyFrames/ObjectAnimationUsingKeyFrames.h"
#include "media/animation/PointAnimation/PointAnimation.h"
#include "media/animation/PointAnimationUsingKeyFrames/PointAnimationUsingKeyFrames.h"
#include "media/animation/Timeline/Timeline.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    using namespace mux::runtime;
    using Point = winrt::Windows::Foundation::Point;
    using Color = winrt::Windows::UI::Color;

    static double interpolate(double from, double to, double t) { return from + (to - from) * t; }
    static Point interpolate(Point from, Point to, double t)
    {
        return { float(interpolate(from.X, to.X, t)), float(interpolate(from.Y, to.Y, t)) };
    }
    static Color interpolate(Color from, Color to, double t)
    {
        auto channel = [t](double a, double b) { return uint8_t(std::clamp(interpolate(a, b, t) + .5, 0., 255.)); };
        return { channel(from.A, to.A), channel(from.R, to.R), channel(from.G, to.G), channel(from.B, to.B) };
    }

    static double add(double a, double b) { return a + b; }
    static Point add(Point a, Point b) { return { a.X + b.X, a.Y + b.Y }; }
    static Color add(Color a, Color b)
    {
        auto sum = [](int a, int b) { return uint8_t(std::min(a + b, 255)); };
        return { sum(a.A, b.A), sum(a.R, b.R), sum(a.G, b.G), sum(a.B, b.B) };
    }

    template<class T, class Curve> static Object evaluate(Curve& curve, double t, Object const& base)
    {
        auto from = curve.From(), to = curve.To(), by = curve.By();
        auto start = from ? from.Value() : read<T>(base);
        auto end = to ? to.Value() : by ? add(start, by.Value()) : read<T>(base);
        if (auto ease = curve.EasingFunction()) t = ease.Ease(t);
        return box(interpolate(start, end, t));
    }

    template<class Frames> static double last_time(Frames const& frames)
    {
        double last{};
        for (auto const& frame : frames)
            last = std::max(last, frame.KeyTime().TimeSpan.count() / 1e7);
        return last;
    }

    template<class Discrete, class Easing, class Spline, class Frames>
    static Object key_value(Frames const& frames, double seconds, Object const& base)
    {
        // Find both neighbors without changing the user's collection order.
        // Equal timestamps use the last key at the current time.
        using Key = decltype(frames.GetAt(0));
        Key left{ nullptr }, right{ nullptr };
        double start{}, end = INFINITY;
        for (auto const& key : frames)
        {
            auto time = key.KeyTime().TimeSpan.count() / 1e7;
            if (time <= seconds && time >= start) { start = time; left = key; }
            if (time > seconds && time < end) { end = time; right = key; }
        }
        auto previous = left ? box(left.Value()) : base;
        if constexpr (std::is_same_v<Key, Animation::ObjectKeyFrame>) return previous;
        else
        {
            if (!right || right.template try_as<Discrete>()) return previous;
            double progress = (seconds - start) / (end - start);
            if (auto key = right.template try_as<Easing>())
            {
                if (auto ease = key.EasingFunction()) progress = ease.Ease(progress);
            }
            if (auto key = right.template try_as<Spline>())
            {
                if (auto spline = key.KeySpline()) progress = get_self<KeySpline>(spline)->progress(progress);
            }
            return box(interpolate(read<decltype(right.Value())>(previous), right.Value(), progress));
        }
    }

#define WINUI_XAML_INTERPOLATION
#include "media/animation/DoubleAnimation/DoubleAnimation.cpp"
#undef WINUI_XAML_INTERPOLATION

#define WINUI_XAML_INTERPOLATION
#include "media/animation/DoubleAnimationUsingKeyFrames/DoubleAnimationUsingKeyFrames.cpp"
#undef WINUI_XAML_INTERPOLATION

#define WINUI_XAML_INTERPOLATION
#include "media/animation/PointAnimation/PointAnimation.cpp"
#undef WINUI_XAML_INTERPOLATION

#define WINUI_XAML_INTERPOLATION
#include "media/animation/PointAnimationUsingKeyFrames/PointAnimationUsingKeyFrames.cpp"
#undef WINUI_XAML_INTERPOLATION

#define WINUI_XAML_INTERPOLATION
#include "media/animation/ColorAnimation/ColorAnimation.cpp"
#undef WINUI_XAML_INTERPOLATION

#define WINUI_XAML_INTERPOLATION
#include "media/animation/ColorAnimationUsingKeyFrames/ColorAnimationUsingKeyFrames.cpp"
#undef WINUI_XAML_INTERPOLATION

#define WINUI_XAML_INTERPOLATION
#include "media/animation/ObjectAnimationUsingKeyFrames/ObjectAnimationUsingKeyFrames.cpp"
#undef WINUI_XAML_INTERPOLATION
}
