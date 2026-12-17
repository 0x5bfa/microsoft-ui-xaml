// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AnimatedVisualPlayer/AnimatedVisualPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AnimatedVisualPlayerAutomationPeer/AnimatedVisualPlayerAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace comp = winrt::Microsoft::UI::Composition;
    using Store = Xaml::implementation::DependencyObject::Source;
    using Time = winrt::Windows::Foundation::TimeSpan;

    AnimatedVisualPlayer::Peer AnimatedVisualPlayer::OnCreateAutomationPeer()
    {
        return Automation::Peers::AnimatedVisualPlayerAutomationPeer(self().as<Controls::AnimatedVisualPlayer>());
    }

    AnimatedVisualPlayer::~AnimatedVisualPlayer()
    {
        if (playing) SetEvent(playing->done.get());
    }

    comp::CompositionObject AnimatedVisualPlayer::ProgressObject()
    {
        if (!progress)
        {
            progress = GetVisualInternal().Compositor().CreatePropertySet();
            progress.InsertScalar(L"Progress", 0.f);
        }
        return progress;
    }

    void AnimatedVisualPlayer::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key == &SourceDescriptor)
        {
            invalidated.revoke();
            if (auto source = Source().try_as<Controls::IDynamicAnimatedVisualSource>())
            {
                invalidated = source.AnimatedVisualInvalidated(auto_revoke, [weak = get_weak()](auto&&, auto&&)
                {
                    if (auto player = weak.get()) player->content();
                });
            }
            content();
        }
        else if (&key == &FallbackContentDescriptor && failed) show_fallback(true);
        else if (&key == &AutoPlayDescriptor && AutoPlay() && IsAnimatedVisualLoaded() && !playing)
            (void)PlayAsync(0, 1, true);
        else if (&key == &PlaybackRateDescriptor) playback();
        else if (&key == &AnimationOptimizationDescriptor)
            animations(playing || AnimationOptimization() == PlayerAnimationOptimization::Latency);
    }

    void AnimatedVisualPlayer::animations(bool enable)
    {
        if (enable == created) return;
        if (auto source = visual.get().try_as<Controls::IAnimatedVisual2>())
        {
            created = enable;
            if (enable) source.CreateAnimations();
            else source.DestroyAnimations();
        }
    }

    void AnimatedVisualPlayer::show_fallback(bool show)
    {
        failed = show;
        auto contentTemplate = FallbackContent();
        auto element = show && contentTemplate ? contentTemplate.LoadContent().try_as<Visual>() : nullptr;
        if (element) validate_child(element);
        if (auto previous = fallback.get()) orphan(previous);
        fallback.set(element);
        if (element) adopt(element);
        InvalidateMeasure();
    }

    void AnimatedVisualPlayer::content()
    {
        auto version = ++revision;
        if (auto previous = visual.get())
        {
            Stop();
            if (revision != version) return;
            visual.set(nullptr);
            if (auto view = previous.RootVisual())
            {
                view.Properties().StopAnimation(L"Progress");
                if (auto parent = view.Parent()) parent.Children().Remove(view);
            }
            previous.Close();
            if (revision != version) return;
            update(DurationDescriptor, Store::Inherited, box_value(Time{}));
            if (revision != version) return;
            update(DiagnosticsDescriptor, Store::Inherited, Object{ nullptr });
            if (revision != version) return;
            update(IsAnimatedVisualLoadedDescriptor, Store::Inherited, box_value(false));
            if (revision != version) return;
            InvalidateMeasure();
        }

        auto source = Source();
        if (!source)
        {
            Stop();
            if (version == revision) show_fallback(false);
            return;
        }

        auto compositor = ProgressObject().Compositor();
        Object diagnostics{ nullptr };
        Controls::IAnimatedVisual value{ nullptr };
        bool eager = AnimationOptimization() == PlayerAnimationOptimization::Latency;
        auto factory = source.try_as<Controls::IAnimatedVisualSource3>();
        if (factory) value = factory.TryCreateAnimatedVisual(compositor, diagnostics, eager).try_as<Controls::IAnimatedVisual>();
        else value = source.TryCreateAnimatedVisual(compositor, diagnostics);
        if (revision != version) return;
        if (!value || !value.RootVisual() || value.Size().x <= 0 || value.Size().y <= 0)
        {
            if (!value)
            {
                show_fallback(true);
                if (revision != version) return;
                Stop();
            }
            else value.Close();
            if (version == revision) update(DiagnosticsDescriptor, Store::Inherited, diagnostics);
            return;
        }

        visual.set(value);
        created = !factory || eager;
        animations(eager);
        if (failed) show_fallback(false);
        if (revision != version) return;
        auto properties = value.RootVisual().Properties();
        properties.InsertScalar(L"Progress", 0.f);
        auto expression = compositor.CreateExpressionAnimation(L"player.Progress");
        expression.SetReferenceParameter(L"player", progress);
        properties.StartAnimation(L"Progress", expression);
        InvalidateMeasure();

        // Loaded callbacks must observe both the duration and diagnostics.
        update(DurationDescriptor, Store::Inherited, box_value(value.Duration()));
        if (revision != version) return;
        update(DiagnosticsDescriptor, Store::Inherited, diagnostics);
        if (revision != version) return;
        update(IsAnimatedVisualLoadedDescriptor, Store::Inherited, box_value(true));
        if (revision != version) return;
        if (auto play = playing) start(play);
        else if (AutoPlay()) (void)PlayAsync(0, 1, true);
    }

    AnimatedVisualPlayer::Action AnimatedVisualPlayer::PlayAsync(double from, double to, bool looped)
    {
        auto version = ++request;
        Stop();
        if (request != version) co_return;
        if (to == 0 && from > 0) to = 1;
        if (from == 1 && to > 0) from = 0;
        auto play = std::make_shared<Play>();
        check_bool(!!play->done);
        play->from = float(std::clamp(from, 0., 1.));
        play->to = float(std::clamp(to, 0., 1.));
        play->looped = looped;
        playing = play;
        if (IsAnimatedVisualLoaded()) start(play);

        // Only the play survives suspension. A looping action must not keep the player alive.
        apartment_context caller;
        co_await resume_on_signal(play->done.get());
        co_await caller;
    }

    void AnimatedVisualPlayer::start(std::shared_ptr<Play> const& play)
    {
        if (play->started || play != playing) return;
        play->started = true;
        animations(true);
        if (play != playing) return;
        auto from = play->from;
        auto to = play->to;
        auto length = (from > to ? 1.f : 0.f) - from + to;
        auto duration = std::chrono::duration_cast<Time>(Duration() * length);
        if (duration < std::chrono::milliseconds(20))
        {
            SetProgress(from);
            return;
        }

        auto compositor = progress.Compositor();
        auto animation = compositor.CreateScalarKeyFrameAnimation();
        auto linear = compositor.CreateLinearEasingFunction();
        animation.Duration(duration);
        animation.InsertKeyFrame(0, from);
        if (from > to)
        {
            auto wrap = (1.f - from) / length;
            animation.InsertKeyFrame(wrap, 1, linear);
            animation.InsertKeyFrame(std::nextafter(wrap, 1.f), 0, linear);
        }
        animation.InsertKeyFrame(1, to, linear);
        if (play->looped)
            animation.IterationBehavior(comp::AnimationIterationBehavior::Forever);
        else
        {
            play->batch = compositor.CreateScopedBatch(comp::CompositionBatchTypes::Animation);
            play->completion = play->batch.Completed([weak = get_weak(), token = std::weak_ptr(play)](auto&&, auto&&)
            {
                if (auto owner = weak.get(); owner && owner->playing == token.lock()) owner->finish();
            });
        }
        progress.StartAnimation(L"Progress", animation);
        play->controller = progress.TryGetAnimationController(L"Progress");
        if (play->controller && PlaybackRate() < 0) play->controller.Progress(1);
        playback();
        if (play->batch) play->batch.End();
        if (playing == play) update(IsPlayingDescriptor, Store::Inherited, box_value(true));
    }

    void AnimatedVisualPlayer::finish()
    {
        auto play = std::exchange(playing, nullptr);
        if (!play) return;
        if (play->batch) play->batch.Completed(play->completion);
        SetEvent(play->done.get());
        if (AnimationOptimization() == PlayerAnimationOptimization::Resources) animations(false);
        if (!playing) update(IsPlayingDescriptor, Store::Inherited, box_value(false));
    }

    void AnimatedVisualPlayer::playback()
    {
        if (playing && playing->controller)
        {
            playing->controller.PlaybackRate(float(PlaybackRate()));
            if (playing->paused || hidden) playing->controller.Pause();
            else playing->controller.Resume();
        }
    }

    void AnimatedVisualPlayer::loaded(bool live, bool deferred)
    {
        FrameworkElement::loaded(live, deferred);
        hidden = !live;
        playback();
    }

    void AnimatedVisualPlayer::Pause()
    {
        if (playing) playing->paused = true;
        playback();
    }

    void AnimatedVisualPlayer::Resume()
    {
        if (playing) playing->paused = false;
        playback();
    }

    void AnimatedVisualPlayer::Stop()
    {
        if (playing) SetProgress(playing->from);
    }

    void AnimatedVisualPlayer::SetProgress(double value)
    {
        animations(true);
        ProgressObject();
        progress.StopAnimation(L"Progress");
        progress.InsertScalar(L"Progress", float(std::clamp(value, 0., 1.)));
        finish();
        if (!playing && AnimationOptimization() == PlayerAnimationOptimization::Resources) animations(false);
    }

    AnimatedVisualPlayer::Size AnimatedVisualPlayer::MeasureOverride(Size const& available)
    {
        auto animation = visual.get();
        if (!animation) return FrameworkElement::MeasureOverride(available);
        auto size = animation.Size();
        auto stretch = Stretch();
        if (stretch == Media::Stretch::None)
            return { std::min(size.x, available.Width), std::min(size.y, available.Height) };
        if (stretch != Media::Stretch::Uniform && std::isfinite(available.Width) && std::isfinite(available.Height))
            return available;
        float scale = std::min(available.Width / size.x, available.Height / size.y);
        if (!std::isfinite(scale)) scale = 1;
        return { size.x * scale, size.y * scale };
    }

    void AnimatedVisualPlayer::paint(Surface& surface, Rect const& bounds, double)
    {
        auto animation = visual.get();
        if (!surface.container || !animation) return;
        auto size = animation.Size();
        float x = bounds.Width / size.x;
        float y = bounds.Height / size.y;
        switch (Stretch())
        {
        case Media::Stretch::None: x = y = 1.f; break;
        case Media::Stretch::Uniform: x = y = std::min(x, y); break;
        case Media::Stretch::UniformToFill: x = y = std::max(x, y); break;
        default: break;
        }
        auto view = animation.RootVisual();
        if (auto parent = view.Parent()) parent.Children().Remove(view);
        view.Scale({ x, y, 1 });
        view.Offset({ (bounds.Width - x * size.x) / 2, (bounds.Height - y * size.y) / 2, 0 });
        surface.container.Children().InsertAtTop(view);
    }

    bool AnimatedVisualPlayer::DefaultAutoPlay() { return true; }

    double AnimatedVisualPlayer::DefaultPlaybackRate() { return 1; }

    Media::Stretch AnimatedVisualPlayer::DefaultStretch() { return Media::Stretch::Uniform; }

    AnimatedVisualPlayer::Visuals AnimatedVisualPlayer::children() { return fallback.get() ? Visuals{ fallback.get() } : Visuals{}; }
}
