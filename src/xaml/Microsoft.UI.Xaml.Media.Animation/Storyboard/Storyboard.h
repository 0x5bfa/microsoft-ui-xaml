// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Media.Animation/Timeline/Timeline.h"
#include "core/diagnostics/XamlProfiler.h"

#include "Media.Animation.Storyboard.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct Storyboard : generated::StoryboardT<Storyboard>
    {
        using Item = Animation::Timeline;
        using Target = Xaml::DependencyObject;
        using Root = Xaml::FrameworkElement;
        ~Storyboard();
        Animation::TimelineCollection Children();
        void Begin() { begin(nullptr); }
        void begin(Root const&);
        struct TargetProperty
        {
            weak_ref<Target> target;
            mux::runtime::Property const* key;
            mux::runtime::Object initial{ nullptr };
        };
        void begin(Root const&, std::span<TargetProperty const> handoff);
        struct ThemeExpansions;
        static std::shared_ptr<ThemeExpansions> prepare_visual_transition();
        void begin_visual_state(Root const&, std::span<TargetProperty const> handoff, bool runThemeAnimations, ThemeExpansions*);
        void begin_visual_transition(Root const&, Animation::Storyboard const& destination, ThemeExpansions&);
        std::vector<TargetProperty> animation_targets(Root const&, bool destination, ThemeExpansions&);
        std::vector<TargetProperty> active_targets(bool readCurrent = false);
        void set_xaml_name(std::wstring_view name) noexcept
        {
            mux::runtime::name_profiled_storyboard(this, name);
        }
        void Stop();
        void Pause();
        void Resume();
        void Seek(Span const&);
        void SeekAlignedToLastTick(Span const& offset) { Seek(offset); }
        void SkipToFill();
        Animation::ClockState GetCurrentState();
        Span GetCurrentTime();
        static void SetTarget(Item const& item, Target const& target) { timeline(item).target = target; }
    private:
        void trace(mux::runtime::StoryboardOperation) noexcept;
        static Timeline& timeline(Item const& item)
        {
            if (!item) throw hresult_invalid_argument();
            return *get_self<Timeline>(item);
        }
        struct Playback;
        enum class ThemeMode { Standalone, Transition, SteadyState };
        void begin(Root const&, std::span<TargetProperty const>, ThemeMode, Animation::Storyboard const& destination, ThemeExpansions*);
        friend struct Track;
        std::shared_ptr<Playback> active;
        mux::runtime::tracker_ref<Animation::TimelineCollection> children{ tracking };
    };
}
