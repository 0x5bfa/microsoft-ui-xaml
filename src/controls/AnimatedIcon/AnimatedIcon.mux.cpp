// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/AnimatedIcon/AnimatedIcon.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void AnimatedIcon::replaced(Property const& key, Object const& old, Object const& next)
    {
        IconElement::replaced(key, old, next);
        if (&key == &SourceDescriptor)
        {
            initialized = false;
            current.clear();
            if (auto previous = animation.get())
            {
                animation.set(nullptr);
                auto view = previous.RootVisual();
                if (auto parent = view.Parent()) parent.Children().Remove(view);
                if (auto closable = previous.try_as<winrt::Windows::Foundation::IClosable>()) closable.Close();
            }
        }
        if (&key == &FallbackIconSourceDescriptor || (&key == &SourceDescriptor && !next)) update_fallback();
    }

    void AnimatedIcon::update_fallback()
    {
        auto source = FallbackIconSource();
        auto icon = source && !animation.get() ? source.CreateIconElement() : nullptr;
        if (icon) validate_child(icon);
        if (auto child = fallback.get()) orphan(child);
        fallback.set(icon);
        if (icon) adopt(icon);
    }

    void AnimatedIcon::prepare()
    {
        IconElement::prepare();
        if (initialized) return;
        auto source = Source();
        if (!source) return;
        Object diagnostics{ nullptr };
        auto visual = source.TryCreateAnimatedVisual(GetVisualInternal().Compositor(), diagnostics);
        if (source != Source()) return;
        initialized = true;
        if (visual && visual.RootVisual())
        {
            animation.set(visual);
            update_fallback();
        }
    }

    AnimatedIcon::Size AnimatedIcon::MeasureOverride(Size const& available)
    {
        auto visual = animation.get();
        if (!visual) return IconElement::MeasureOverride(available);
        auto size = visual.Size();
        if (size.x <= 0 || size.y <= 0) return {};
        float scale = std::min(available.Width / size.x, available.Height / size.y);
        if (!std::isfinite(scale)) scale = 1;
        return { size.x * scale, size.y * scale };
    }

    void AnimatedIcon::paint(Surface& surface, Rect const& bounds, double)
    {
        auto visual = animation.get();
        if (!surface.container || !visual) return;
        auto size = visual.Size();
        if (size.x <= 0 || size.y <= 0) return;
        auto view = visual.RootVisual();
        auto scale = std::min(bounds.Width / size.x, bounds.Height / size.y);
        auto x = FlowDirection() == Xaml::FlowDirection::RightToLeft && MirroredWhenRightToLeft() ? -scale : scale;
        view.Scale({ x, scale, 1 });
        view.Offset({ (bounds.Width - x * size.x) / 2, (bounds.Height - scale * size.y) / 2, 0 });
        if (auto parent = view.Parent()) parent.Children().Remove(view);
        surface.container.Children().InsertAtTop(view);
        if (auto brush = Foreground().try_as<Media::SolidColorBrush>())
            Source().SetColorProperty(L"Foreground", brush.Color());

        hstring state;
        for (auto owner = self(); owner && state.empty(); owner = node(owner).visual_parent())
            state = GetState(owner);
        if (current != state && animation.get() == visual) set_progress(state);
    }

    void AnimatedIcon::set_progress(hstring const& state)
    {
        auto visual = animation.get();
        auto markers = Source().Markers();
        auto name = current + L"To" + state;
        current = state;
        auto start = name + L"_Start";
        auto end = name + L"_End";
        auto properties = visual.RootVisual().Properties();
        bool animate = false;
        float from = NAN, to = 0.f;
        if (markers && markers.HasKey(start) && markers.HasKey(end))
        {
            from = float(markers.Lookup(start));
            to = float(markers.Lookup(end));
            segment = std::abs(to - from);
            animate = true;
        }
        else
        {
            // Match the original marker precedence, including transitions from another state.
            std::optional<float> frame;
            if (markers)
            {
                for (auto const& key : { end, start, name, state })
                {
                    if (!markers.HasKey(key)) continue;
                    frame = float(markers.Lookup(key));
                    break;
                }
                if (!frame)
                {
                    auto suffix = L"To" + state + L"_End";
                    for (auto const& pair : markers)
                        if (std::wstring_view(pair.Key()).ends_with(suffix))
                        {
                            frame = float(pair.Value());
                            break;
                        }
                }
            }
            if (frame) to = *frame;
            else if (!state.empty())
            {
                wchar_t* tail{};
                float value = wcstof(state.c_str(), &tail);
                if (tail == state.c_str() + state.size() && std::isfinite(value))
                {
                    to = value;
                    animate = true;
                }
            }
        }
        auto duration = std::chrono::duration_cast<winrt::Windows::Foundation::TimeSpan>(visual.Duration() * segment);
        BOOL enabled = TRUE;
        if (animate) SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        if (animate && enabled && duration >= std::chrono::milliseconds(20))
        {
            auto compositor = properties.Compositor();
            auto curve = compositor.CreateScalarKeyFrameAnimation();
            curve.Duration(duration);
            if (std::isfinite(from)) curve.InsertKeyFrame(0, from);
            curve.InsertKeyFrame(1, to, compositor.CreateLinearEasingFunction());
            properties.StartAnimation(L"Progress", curve);
        }
        else
        {
            properties.StopAnimation(L"Progress");
            properties.InsertScalar(L"Progress", to);
        }
    }
}
