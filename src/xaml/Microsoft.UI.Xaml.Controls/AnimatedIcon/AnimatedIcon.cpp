// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/AnimatedIconTestHooks/AnimatedIconTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedIcon.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void AnimatedIcon::replaced(Property const& key, Object const& old, Object const& next)
    {
        IconElement::replaced(key, old, next);
        if (&key == &SourceDescriptor)
        {
            initialized = false;
            cancel_batch();
            pending.clear();
            current.clear();
            requested.clear();
            segment = 1.f;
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
        if (requested != state && animation.get() == visual) set_progress(state);
    }

    void AnimatedIcon::cancel_batch()
    {
        completed.revoke();
        batch = nullptr;
        accelerated = false;
    }

    void AnimatedIcon::set_progress(hstring const& state)
    {
        requested = state;
        if (behavior == Behavior::Cut || !queueLength)
        {
            pending.clear();
            transition(state, 1.f);
            return;
        }

        pending.push_back(state);
        if (batch && pending.size() > queueLength)
        {
            // Interrupt the active segment with the oldest queued transition.
            cancel_batch();
        }
        else if (batch && behavior == Behavior::SpeedUpQueueOne && !accelerated)
        {
            auto markers = Source().Markers();
            auto end = lastSegment + L"_End";
            if (markers && markers.HasKey(end))
                play(NAN, static_cast<float>(markers.Lookup(end)), speedUpMultiplier);
        }
        advance();
    }

    void AnimatedIcon::advance()
    {
        // A single marker or a duration below the animation threshold completes synchronously.
        while (!batch && !pending.empty() && animation.get())
        {
            auto state = std::move(pending.front());
            pending.pop_front();
            transition(state, behavior == Behavior::SpeedUpQueueOne && !pending.empty() ? speedUpMultiplier : 1.f);
        }
    }

    void AnimatedIcon::transition(hstring const& state, float rate)
    {
        auto visual = animation.get();
        auto markers = Source().Markers();
        auto name = current + L"To" + state;
        current = state;
        auto start = name + L"_Start";
        auto end = name + L"_End";
        lastSegment = name;
        lastStart.clear();
        lastEnd.clear();
        if (markers && markers.HasKey(start) && markers.HasKey(end))
        {
            lastStart = start;
            lastEnd = end;
            play(float(markers.Lookup(start)), float(markers.Lookup(end)), rate);
        }
        else
        {
            std::optional<float> frame;
            if (markers)
            {
                for (auto const& key : { end, start, name, state })
                {
                    if (!markers.HasKey(key)) continue;
                    frame = float(markers.Lookup(key));
                    if (key == start) lastStart = key;
                    else lastEnd = key;
                    break;
                }
                if (!frame)
                {
                    auto suffix = L"To" + state + L"_End";
                    for (auto const& pair : markers)
                        if (std::wstring_view(pair.Key()).find(suffix) != std::wstring_view::npos)
                        {
                            frame = float(pair.Value());
                            lastEnd = pair.Key();
                            break;
                        }
                }
            }
            if (!frame)
            {
                wchar_t* tail{};
                float value = wcstof(state.c_str(), &tail);
                if (tail == state.c_str() + state.size() && std::isfinite(value))
                {
                    lastEnd = state;
                    play(NAN, value, rate);
                }
                else
                {
                    lastEnd = L"0.0";
                    frame = 0.f;
                }
            }
            if (frame)
            {
                cancel_batch();
                auto properties = visual.RootVisual().Properties();
                properties.StopAnimation(L"Progress");
                properties.InsertScalar(L"Progress", *frame);
            }
        }
        UI::Private::Controls::implementation::AnimatedIconTestHooks::notify(self().as<Controls::AnimatedIcon>());
    }

    void AnimatedIcon::play(float from, float to, float rate)
    {
        cancel_batch();
        auto visual = animation.get();
        auto properties = visual.RootVisual().Properties();
        if (std::isfinite(from)) segment = std::abs(to - from);
        using TimeSpan = winrt::Windows::Foundation::TimeSpan;
        double ticks = rate > 0 ? double(visual.Duration().count()) * segment * durationMultiplier / rate : 0.;
        auto duration = ticks > 0 && ticks < double(TimeSpan::max().count()) ? TimeSpan{ int64_t(ticks) } : TimeSpan{};
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        if (!enabled || duration < std::chrono::milliseconds(20))
        {
            properties.StopAnimation(L"Progress");
            properties.InsertScalar(L"Progress", to);
            return;
        }

        auto compositor = properties.Compositor();
        auto curve = compositor.CreateScalarKeyFrameAnimation();
        curve.Duration(duration);
        if (std::isfinite(from)) curve.InsertKeyFrame(0, from);
        curve.InsertKeyFrame(1, to, compositor.CreateLinearEasingFunction());
        accelerated = rate != 1.f;
        batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
        completed = batch.Completed(auto_revoke, [weak = get_weak()](auto const& sender, auto const&)
        {
            if (auto owner = weak.get(); owner && sender == owner->batch)
            {
                owner->cancel_batch();
                owner->advance();
            }
        });
        properties.StartAnimation(L"Progress", curve);
        batch.End();
    }

    AnimatedIcon::Visuals AnimatedIcon::children() { return fallback.get() ? Visuals{ fallback.get() } : Visuals{}; }
}
