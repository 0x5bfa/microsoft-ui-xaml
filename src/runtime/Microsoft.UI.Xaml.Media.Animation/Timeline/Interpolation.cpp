// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ColorAnimation/ColorAnimation.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ColorAnimationUsingKeyFrames/ColorAnimationUsingKeyFrames.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/DoubleAnimation/DoubleAnimation.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/DoubleAnimationUsingKeyFrames/DoubleAnimationUsingKeyFrames.mux.h"
#include "Media.Animation.DoubleKeyFrame.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/KeySpline/KeySpline.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ObjectAnimationUsingKeyFrames/ObjectAnimationUsingKeyFrames.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/PointAnimation/PointAnimation.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/PointAnimationUsingKeyFrames/PointAnimationUsingKeyFrames.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Timeline/Timeline.mux.h"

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

    Timeline::Object DoubleAnimation::sample(double, double progress, Object const& base)
    {
        return evaluate<double>(*this, progress, base);
    }

    double DoubleAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object DoubleAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscreteDoubleKeyFrame, Animation::EasingDoubleKeyFrame,
            Animation::SplineDoubleKeyFrame>(KeyFrames(), seconds, base);
    }

    Timeline::Object PointAnimation::sample(double, double progress, Object const& base)
    {
        return evaluate<Point>(*this, progress, base);
    }

    double PointAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object PointAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscretePointKeyFrame, Animation::EasingPointKeyFrame,
            Animation::SplinePointKeyFrame>(KeyFrames(), seconds, base);
    }

    Timeline::Object ColorAnimation::sample(double, double progress, Object const& base)
    {
        return evaluate<Color>(*this, progress, base);
    }

    double ColorAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object ColorAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscreteColorKeyFrame, Animation::EasingColorKeyFrame,
            Animation::SplineColorKeyFrame>(KeyFrames(), seconds, base);
    }

    double ObjectAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object ObjectAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscreteObjectKeyFrame, void, void>(KeyFrames(), seconds, base);
    }
}
