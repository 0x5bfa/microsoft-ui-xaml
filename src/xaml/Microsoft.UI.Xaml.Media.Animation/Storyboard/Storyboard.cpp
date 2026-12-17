// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "xaml/Microsoft.UI.Xaml.Markup/MarkupExtension/MarkupServices.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Storyboard/Storyboard.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Timeline/Timeline.h"
#include "xaml/Microsoft.UI.Xaml.Markup/XamlReader/Syntax.h"
#include "ThemeMotion.h"
#include "core/diagnostics/XamlEtw.h"
#include <chrono>

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    using namespace mux::runtime;
    using Target = Xaml::DependencyObject;
    using Node = Xaml::implementation::DependencyObject;
    using Item = Animation::Timeline;
    using Clock = std::chrono::steady_clock;
    using Seconds = std::chrono::duration<double>;
    using Span = winrt::Windows::Foundation::TimeSpan;
    using Timer = winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer;

    static Identifier resolve_path(Target& target, std::wstring_view path)
    {
        while (target && !path.empty())
        {
            bool qualified = path.front() == L'(';
            auto end = qualified ? path.find(L')') : path.find(L'.');
            if (qualified && end == path.npos) break;
            auto part = qualified ? path.substr(1, end - 1) : path.substr(0, end);
            auto split = part.rfind(L'.');
            auto name = part.substr(split + 1);
            auto id = find_property(target, name);
            if (!id && qualified && split != part.npos)
            {
                auto owner = part.substr(0, split);
                owner.remove_prefix(owner.rfind(L':') + 1);
                for (auto key : properties)
                    if (key->attached && key->name == name &&
                        (key->owner == owner || key->owner.substr(key->owner.rfind(L'.') + 1) == owner))
                    {
                        id = property(*key);
                        break;
                    }
            }
            if (!id) break;
            if (qualified) ++end;
            if (end >= path.size()) return id;
            if (path[end] != L'.') break;
            path.remove_prefix(end + 1);
            target = target.GetValue(id).try_as<Target>();
        }
        throw hresult_invalid_argument(L"Invalid animation target path");
    }

    static bool theme_animations_enabled()
    {
        BOOL animate = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
        return animate;
    }

    struct Storyboard::ThemeExpansions
    {
        struct Entry
        {
            weak_ref<Item> timeline;
            weak_ref<Target> owner;
            bool steady;
            Animation::TimelineCollection timelines{ nullptr };
            std::optional<std::vector<Motion>> effects;
        };
        std::vector<Entry> entries;

        Entry expansion(Item const& item, Target const& owner, Root const& scope,
            Animation::IThemeAnimationBaseOverrides const& custom, bool steady)
        {
            auto found = std::find_if(entries.begin(), entries.end(), [&](Entry const& entry)
            {
                return entry.steady == steady && entry.timeline.get() == item && entry.owner.get() == owner;
            });
            if (found != entries.end()) return *found;
            Entry result{ make_weak(item), weak_ref<Target>(owner), steady };
            if (custom)
            {
                result.timelines = Animation::TimelineCollection();
                DynamicTimelineTrace trace;
                custom.CreateTimelinesInternal(steady, result.timelines);
            }
            else result.effects = theme_motion(item, scope, owner, steady);
            if (result.timelines || result.effects) entries.push_back(result);
            return result;
        }
    };

    struct Track
    {
        using ThemeMode = Storyboard::ThemeMode;
        weak_ref<Item> timeline;
        weak_ref<Target> target;
        Identifier property{ nullptr };
        std::vector<Track> children;
        Animation::TimelineCollection generatedTimelines{ nullptr };
        hstring themeType;
        weak_ref<Target> themeOwner;
        hstring themePath;
        Motion::Sample motion;
        Object handoff{ nullptr };
        double start{}, duration{}, speed{}, length{};
        bool reverse{}, hold{}, completed{}, applied{}, generatedTheme{};

        double end() const { return start + length / speed; }

        static Track build(Item const& item, Xaml::FrameworkElement const& scope, Target owner,
            hstring path, std::vector<Item>& ancestors, ThemeMode themes, Storyboard::ThemeExpansions* expansions)
        {
            if (std::find(ancestors.begin(), ancestors.end(), item) != ancestors.end())
                throw hresult_invalid_argument(L"Cyclic storyboard");
            auto data = get_self<Timeline>(item);
            Track track;
            track.timeline = item;
            auto group = item.try_as<Animation::Storyboard>();
            auto begin = item.BeginTime();
            track.start = begin ? Seconds(begin.Value()).count() : 0;
            track.speed = item.SpeedRatio();
            if (track.speed <= 0 || !std::isfinite(track.speed)) throw hresult_invalid_argument();
            track.reverse = item.AutoReverse();
            track.hold = item.FillBehavior() == FillBehavior::HoldEnd;
            if (auto direct = data->target.get()) owner = direct;
            else if (auto name = Animation::Storyboard::GetTargetName(item); !name.empty())
            {
                auto root = scope ? scope : owner.try_as<Xaml::FrameworkElement>();
                if (!root) throw hresult_invalid_argument(L"Storyboard requires a name scope");
                owner = root.FindName(name).try_as<Target>();
                if (!owner) throw hresult_invalid_argument(name);
            }
            if (auto value = Animation::Storyboard::GetTargetProperty(item); !value.empty()) path = value;
            Animation::TimelineCollection generated{ nullptr };
            std::optional<std::vector<Motion>> effects;
            bool steady = themes == ThemeMode::SteadyState;
            if (group) generated = group.Children();
            else
            {
                auto custom = item.try_as<Animation::IThemeAnimationBaseOverrides>();
                Storyboard::ThemeExpansions standalone;
                auto expansion = (expansions ? *expansions : standalone).expansion(item, owner, scope, custom,
                    steady || (custom && themes == ThemeMode::Standalone && !theme_animations_enabled()));
                if (expansion.timelines || expansion.effects)
                {
                    track.themeType = get_class_name(item);
                    track.themeOwner = owner;
                    track.themePath = path;
                    generated = track.generatedTimelines = expansion.timelines;
                    effects = std::move(expansion.effects);
                }
            }
            if (generated)
            {
                ancestors.push_back(item);
                for (auto const& child : generated)
                {
                    auto built = build(child, scope, owner, path, ancestors, themes, expansions);
                    track.duration = std::max(track.duration, built.end());
                    track.children.push_back(std::move(built));
                }
                ancestors.pop_back();
            }
            else if (effects)
            {
                if (!steady) track.duration = data->natural();
                for (auto& effect : *effects)
                {
                    auto& child = track.children.emplace_back();
                    child.timeline = item;
                    child.target = effect.target;
                    child.property = effect.property;
                    child.hold = true;
                    child.speed = 1;
                    child.motion = std::move(effect.sample);
                }
            }
            else
            {
                if (!owner) throw hresult_invalid_argument(L"Missing animation target");
                track.property = resolve_path(owner, path);
                track.target = owner;
                track.duration = data->natural();
            }
            auto duration = item.Duration();
            if (duration.Type == DurationType::TimeSpan) track.duration = Seconds(duration.TimeSpan).count();
            if (duration.Type == DurationType::Forever) track.duration = INFINITY;
            for (auto& child : track.children)
                if (child.motion) child.duration = child.length = steady ? 0. : track.duration;
            auto repeat = item.RepeatBehavior();
            if (repeat.Type == RepeatBehaviorType::Forever) track.length = INFINITY;
            else if (repeat.Type == RepeatBehaviorType::Duration) track.length = Seconds(repeat.Duration).count();
            else if (repeat.Count == 0) track.length = 0;
            else track.length = track.duration * (track.reverse ? 2 : 1) * repeat.Count;
            if (!(track.duration >= 0) || !(track.length >= 0)) throw hresult_invalid_argument();
            return track;
        }

        // Only the last animation to claim a property may change or release it.
        using Key = std::pair<void*, Property const*>;
        inline static thread_local std::map<Key, Track*> owners;
        Key key{};

        void clear()
        {
            for (auto& child : children) child.clear();
            if (!std::exchange(applied, false)) return;
            auto entry = owners.find(key);
            if (entry == owners.end() || entry->second != this) return;
            owners.erase(entry);
            if (auto element = target.get())
                get_self<Node>(element)->update(*key.second, Node::Source::Animation, std::nullopt);
        }

        double apply(double time, std::vector<Item>& finished, bool const& canceled)
        {
            if (canceled) return 0;
            auto item = timeline.get();
            if (!item || time < start)
            {
                clear();
                completed = false;
                return 0;
            }
            double elapsed = (time - start) * speed;
            bool done = elapsed >= length;
            double cycle = reverse ? 2 * duration : duration;
            double local = std::min(elapsed, length);
            if (cycle > 0 && std::isfinite(cycle))
            {
                double position = std::fmod(local, cycle);
                if (done && local > 0 && position == 0) position = cycle;
                local = position > duration ? cycle - position : position;
            }
            else if (!cycle) local = 0;
            for (auto& child : children)
            {
                child.apply(local, finished, canceled);
                if (canceled) return local;
            }
            if (done && !hold) clear();
            else if (auto element = target.get())
            {
                auto& field = descriptor(property);
                if (!applied)
                {
                    key = { get_abi(element), &field };
                    owners[key] = this;
                    applied = true;
                }
                auto entry = owners.find(key);
                if (entry == owners.end() || entry->second != this) return local;
                double t = duration > 0 ? local / duration : 1;
                auto base = handoff ? handoff : element.GetAnimationBaseValue(property);
                auto value = motion ? motion(t, base) : get_self<Timeline>(item)->sample(local, t, base);
                value = converted_value(field.xbfProperty, value);
                // A discrete Object keyframe can carry a XAML literal. Convert it using the animated property.
                if (field.initial)
                    if (auto text = value.try_as<hstring>())
                        value = markup::syntax::typed_literal(markup::target_member(property).Type(), *text, nullptr);
                get_self<Node>(element)->update(field, Node::Source::Animation, value);
            }
            if (done && !completed && !motion && !generatedTheme) finished.push_back(item);
            completed = done;
            return local;
        }
    };

    struct Storyboard::Playback
    {
        Track root;
        Timer timer{ nullptr };
        Clock::time_point origin;
        double position{}, offset{};
        bool paused{}, canceled{};
        ClockState state{ ClockState::Active };

        void seek(double time)
        {
            if (canceled) return;
            origin = Clock::now();
            offset = time;
            tick(time);
        }

        void tick(double time)
        {
            // Before its start, the clock keeps its last sampled value.
            if (canceled || time < 0) return;
            std::vector<Item> finished;
            auto end = root.end();
            position = root.apply(time, finished, canceled);
            if (canceled) return;
            state = time < end ? ClockState::Active : root.hold ? ClockState::Filling : ClockState::Stopped;
            if (timer && state != ClockState::Active) timer.Stop();
            for (auto const& item : finished)
            {
                if (canceled) return;
                get_self<Timeline>(item)->complete();
            }
        }

        double now() const { return offset + Seconds(Clock::now() - origin).count(); }

        void play()
        {
            if (!canceled && !paused && state == ClockState::Active && timer) timer.Start();
        }

        void cancel()
        {
            if (std::exchange(canceled, true)) return;
            state = ClockState::Stopped;
            if (auto prior = std::exchange(timer, nullptr)) prior.Stop();
            root.clear();
        }
    };

    Animation::TimelineCollection Storyboard::Children()
    {
        if (!children.get()) children.set(Animation::TimelineCollection());
        return children.get();
    }

    static Object transition_start_value(Item const& item)
    {
        auto endpoint = [](auto const& animation) -> Object
        {
            auto value = animation.From();
            if (!value) value = animation.To();
            return value;
        };
        auto firstKeyFrame = [](auto const& animation) -> Object
        {
            auto frames = animation.KeyFrames();
            return frames && frames.Size() ? box_value(frames.GetAt(0).Value()) : nullptr;
        };
        if (auto value = item.try_as<Animation::DoubleAnimation>()) return endpoint(value);
        if (auto value = item.try_as<Animation::ColorAnimation>()) return endpoint(value);
        if (auto value = item.try_as<Animation::PointAnimation>()) return endpoint(value);
        if (auto value = item.try_as<Animation::DoubleAnimationUsingKeyFrames>()) return firstKeyFrame(value);
        if (auto value = item.try_as<Animation::ColorAnimationUsingKeyFrames>()) return firstKeyFrame(value);
        if (auto value = item.try_as<Animation::PointAnimationUsingKeyFrames>()) return firstKeyFrame(value);
        return nullptr;
    }

    enum class TargetValue { None, Initial, Current };

    static std::vector<Storyboard::TargetProperty> track_targets(Track const& track, TargetValue value)
    {
        std::vector<Storyboard::TargetProperty> targets;
        auto collect = [&](auto const& self, Track const& item, bool theme) -> void
        {
            theme = theme || !item.themeType.empty();
            if (auto target = item.target.get(); item.property && target && (value != TargetValue::Current || item.applied))
            {
                Object sample{ nullptr };
                if (value == TargetValue::Current) sample = target.GetValue(item.property);
                else if (value == TargetValue::Initial && !theme)
                    if (auto timeline = item.timeline.get()) sample = transition_start_value(timeline);
                targets.push_back({ item.target, &descriptor(item.property), sample });
            }
            for (auto const& child : item.children) self(self, child, theme);
        };
        collect(collect, track, false);
        return targets;
    }

    static void append_theme_transitions(Track& transition, Track const& destination, Storyboard::Root const& scope,
        Storyboard::ThemeExpansions& expansions)
    {
        struct Claim
        {
            hstring type;
            Storyboard::TargetProperty property;
        };
        std::vector<Claim> claims;
        auto collect = [&](auto const& self, Track const& track) -> void
        {
            if (!track.themeType.empty())
                for (auto& target : track_targets(track, TargetValue::None))
                    claims.push_back({ track.themeType, std::move(target) });
            else
                for (auto const& child : track.children) self(self, child);
        };
        collect(collect, transition);

        std::vector<Track> generated;
        auto append = [&](auto const& self, Track const& track) -> void
        {
            if (track.themeType.empty())
            {
                for (auto const& child : track.children) self(self, child);
                return;
            }
            auto targets = track_targets(track, TargetValue::None);
            if (targets.empty() || std::any_of(targets.begin(), targets.end(), [&](auto const& target)
            {
                return std::any_of(claims.begin(), claims.end(), [&](auto const& claim)
                {
                    return claim.type == track.themeType && claim.property.key == target.key &&
                        claim.property.target.get() == target.target.get();
                });
            })) return;

            auto item = track.timeline.get();
            if (!item) return;
            std::vector<Item> ancestry;
            auto dynamic = Track::build(item, scope, track.themeOwner.get(), track.themePath, ancestry,
                Track::ThemeMode::Transition, &expansions);
            // The generated storyboard runs the expanded children outside
            // the destination's timing hierarchy.
            dynamic.start = 0;
            dynamic.speed = 1;
            dynamic.reverse = false;
            dynamic.hold = true;
            dynamic.generatedTheme = true;
            dynamic.duration = dynamic.length = 0;
            for (auto const& child : dynamic.children)
                dynamic.duration = dynamic.length = std::max(dynamic.duration, child.end());
            transition.duration = transition.length = std::max(transition.duration, dynamic.end());
            generated.push_back(std::move(dynamic));
        };
        append(append, destination);
        transition.children.insert(transition.children.begin(), std::make_move_iterator(generated.begin()),
            std::make_move_iterator(generated.end()));
    }

    std::shared_ptr<Storyboard::ThemeExpansions> Storyboard::prepare_visual_transition()
    {
        return std::make_shared<ThemeExpansions>();
    }

    std::vector<Storyboard::TargetProperty> Storyboard::animation_targets(Root const& scope, bool destination,
        ThemeExpansions& expansions)
    {
        std::vector<Item> ancestry;
        return track_targets(Track::build(get_strong().as<Item>(), scope, scope, {}, ancestry,
            destination ? ThemeMode::SteadyState : ThemeMode::Transition, &expansions),
            destination ? TargetValue::Initial : TargetValue::None);
    }

    std::vector<Storyboard::TargetProperty> Storyboard::active_targets(bool readCurrent)
    {
        return active ? track_targets(active->root, readCurrent ? TargetValue::Current : TargetValue::None) :
            std::vector<TargetProperty>{};
    }

    Storyboard::~Storyboard()
    {
        trace(StoryboardOperation::Destroyed);
        try
        {
            tracking.check_thread();
            if (auto run = std::exchange(active, nullptr)) run->cancel();
        }
        catch (...) { /* Dispatcher shutdown can precede final release. */ }
    }

    void Storyboard::trace(StoryboardOperation operation) noexcept
    {
        bool destroyed = operation == StoryboardOperation::Destroyed;
        bool enabled = storyboard_profiler_enabled();
        if (!enabled && !destroyed && operation != StoryboardOperation::BeginRequested) return;
        auto run = active.get();
        wchar_t const* state = destroyed ? L"Destroyed" : L"Stopped";
        if (!destroyed && run && run->state != ClockState::Stopped)
            state = run->paused ? L"Paused" : run->state == ClockState::Filling ? L"Filling" : L"Active";
        uint32_t count{};
        try
        {
            if (enabled && !destroyed)
                if (auto collection = children.get()) count = collection.Size();
        }
        catch (...) { /* A diagnostic query must not affect playback. */ }
        profile_storyboard(this, operation, state, run && run->paused, run && !run->canceled, count);
    }

    void Storyboard::begin(Root const& scope)
    {
        begin(scope, {});
    }

    static bool uses_handoff(Item const& item)
    {
        if (auto value = item.try_as<Animation::DoubleAnimation>()) return !value.From() && !!value.To();
        if (auto value = item.try_as<Animation::ColorAnimation>()) return !value.From() && !!value.To();
        if (auto value = item.try_as<Animation::PointAnimation>()) return !value.From() && !!value.To();
        return false;
    }

    void Storyboard::begin(Root const& scope, std::span<TargetProperty const> handoff)
    {
        begin(scope, handoff, ThemeMode::Standalone, nullptr, nullptr);
    }

    void Storyboard::begin_visual_state(Root const& scope, std::span<TargetProperty const> handoff, bool runThemeAnimations,
        ThemeExpansions* expansions)
    {
        begin(scope, handoff, runThemeAnimations && theme_animations_enabled() ? ThemeMode::Transition : ThemeMode::SteadyState,
            nullptr, expansions);
    }

    void Storyboard::begin_visual_transition(Root const& scope, Animation::Storyboard const& destination,
        ThemeExpansions& expansions)
    {
        begin(scope, {}, ThemeMode::Transition, destination, &expansions);
    }

    void Storyboard::begin(Root const& scope, std::span<TargetProperty const> handoff, ThemeMode themes,
        Animation::Storyboard const& destination, ThemeExpansions* expansions)
    {
        tracking.check_thread();
        trace(StoryboardOperation::BeginRequested);
        std::shared_ptr<Playback> run;
        try
        {
            run = std::make_shared<Playback>();
            std::vector<Item> ancestry;
            run->root = Track::build(get_strong().as<Item>(), scope, scope, {}, ancestry, themes, expansions);
            if (destination && run->root.end() > 0 && theme_animations_enabled())
            {
                auto steady = Track::build(destination, scope, scope, {}, ancestry, ThemeMode::SteadyState, expansions);
                append_theme_transitions(run->root, steady, scope, *expansions);
            }
            if (!handoff.empty())
            {
                auto use = [&](auto const& self, Track& track) -> void
                {
                    if (auto target = track.target.get(); track.property && target)
                    {
                        auto& property = descriptor(track.property);
                        auto value = std::find_if(handoff.begin(), handoff.end(), [&](auto const& candidate)
                            { return candidate.key == &property && candidate.target.get() == target; });
                        if (value != handoff.end())
                            if (auto item = track.timeline.get(); item && uses_handoff(item)) track.handoff = value->initial;
                    }
                    for (auto& child : track.children) self(self, child);
                };
                use(use, run->root);
            }
            auto queue = DispatcherQueue();
            if (run->root.end() > 0)
            {
                if (!queue) throw hresult_wrong_thread();
                run->timer = queue.CreateTimer();
                run->timer.Interval(std::chrono::milliseconds(16));
                run->timer.IsRepeating(true);
                run->timer.Tick([weak = std::weak_ptr<Playback>(run), storyboard = get_weak()](auto const& sender, auto const&)
                {
                    auto playback = weak.lock();
                    if (!playback || playback->canceled) { sender.Stop(); return; }
                    if (playback->paused) return;
                    try
                    {
                        playback->tick(playback->now());
                        if (auto owner = storyboard.get(); owner && owner->active == playback)
                            owner->trace(StoryboardOperation::Observed);
                    }
                    catch (...) { playback->cancel(); throw; }
                });
            }
            if (auto old = std::exchange(active, run)) old->cancel();
            run->seek(0);
            run->play();
            if (active == run) trace(StoryboardOperation::Begin);
        }
        catch (...)
        {
            trace(StoryboardOperation::BeginFailed);
            if (run && active == run) Stop();
            throw;
        }
    }

    void Storyboard::Stop()
    {
        tracking.check_thread();
        if (auto run = std::exchange(active, nullptr))
        {
            run->cancel();
            trace(StoryboardOperation::StopRequested);
        }
    }

    void Storyboard::Pause()
    {
        tracking.check_thread();
        auto run = active;
        if (!run || run->paused || run->state != ClockState::Active) return;
        run->paused = true;
        run->timer.Stop();
        run->seek(run->now());
        if (active == run) trace(StoryboardOperation::PauseRequested);
    }

    void Storyboard::Resume()
    {
        tracking.check_thread();
        auto run = active;
        if (!run || !run->paused) return;
        run->paused = false;
        run->origin = Clock::now();
        run->play();
        trace(StoryboardOperation::ResumeRequested);
    }

    void Storyboard::Seek(Span const& time)
    {
        tracking.check_thread();
        if (auto run = active)
        {
            run->seek(Seconds(time).count());
            run->play();
        }
    }

    void Storyboard::SkipToFill()
    {
        tracking.check_thread();
        if (auto run = active)
        {
            if (!std::isfinite(run->root.end())) throw hresult_illegal_method_call();
            run->seek(run->root.end());
        }
    }

    ClockState Storyboard::GetCurrentState()
    {
        tracking.check_thread();
        return active ? active->state : ClockState::Stopped;
    }

    Span Storyboard::GetCurrentTime()
    {
        tracking.check_thread();
        return GetCurrentState() == ClockState::Stopped ? Span{} : std::chrono::round<Span>(Seconds(active->position));
    }

    void Storyboard::Begin() { begin(nullptr); }

    void Storyboard::set_xaml_name(std::wstring_view name) noexcept
    {
        mux::runtime::name_profiled_storyboard(this, name);
    }

    void Storyboard::SeekAlignedToLastTick(Span const& offset) { Seek(offset); }

    void Storyboard::SetTarget(Item const& item, Target const& target) { timeline(item).target = target; }

    Timeline& Storyboard::timeline(Item const& item)
    {
        if (!item) throw hresult_invalid_argument();
        return *get_self<Timeline>(item);
    }
}
