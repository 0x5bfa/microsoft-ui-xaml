// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <uxtheme.h>
#include <vsanimation.h>
#include <map>

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation::transitions
{
    using Element = Xaml::UIElement;
    using Point = winrt::Windows::Foundation::Point;
    using Rect = winrt::Windows::Foundation::Rect;
    using Span = winrt::Windows::Foundation::TimeSpan;
    using Board = Animation::Storyboard;
    using Boards = winrt::Windows::Foundation::Collections::IVector<Board>;
    using Trigger = Xaml::TransitionTrigger;
    using Parent = Xaml::TransitionParent;

    inline constexpr auto opacity = L"Opacity";
    inline constexpr auto x = L"RenderTransform.TranslateX";
    inline constexpr auto y = L"RenderTransform.TranslateY";
    inline constexpr auto sx = L"RenderTransform.ScaleX";
    inline constexpr auto sy = L"RenderTransform.ScaleY";
    inline constexpr auto cx = L"RenderTransform.CenterX";
    inline constexpr auto cy = L"RenderTransform.CenterY";
    inline constexpr auto clipX = L"Clip.Transform.TranslateX";
    inline constexpr auto clipY = L"Clip.Transform.TranslateY";
    inline constexpr auto clipSx = L"Clip.Transform.ScaleX";
    inline constexpr auto clipSy = L"Clip.Transform.ScaleY";
    inline constexpr auto clipCx = L"Clip.Transform.CenterX";
    inline constexpr auto clipCy = L"Clip.Transform.CenterY";

    struct Curve { Point first, second; };

    // All transforms for one target share a storyboard. Multiple segments
    // on a property form a single animation rather than competing clocks.
    struct Tracks
    {
        Tracks(Element const&, Rect const&);
        Board board;
        Rect bounds;
        void key(std::wstring_view path, double value, int64_t ms, std::optional<Curve> curve = {},
            int64_t firstStart = 0);
        void ease(std::wstring_view, double value, int64_t ms, Animation::EasingFunctionBase const&);
        void segment(std::wstring_view, double from, double to, int64_t start, int64_t duration, Curve);
        void theme(int story, int target, Point from = {}, Point to = {}, bool clip = false,
            int64_t delay = 0, std::optional<double> initialOpacity = {});
        void append(Boards const&) const;
    private:
        std::map<std::wstring_view, Animation::DoubleAnimationUsingKeyFrames> properties;
    };

    struct Context
    {
        bool adding{}, deleting{}, reordered{}, reset{}, grid{}, multiple{}, fast{}, provider{};
        bool mixed() const { return adding && deleting; }
        bool known() const { return adding || deleting || reordered || reset; }
    };
    bool is_recycled(Element const&);
    Context context(Element const&);
    void collection(Context, Element const&, Rect const&, Rect const&, Trigger, Boards const&, Parent&);
    void navigate(Animation::NavigationThemeTransition const&, Element const&, Rect const&, Trigger, Boards const&);
}
