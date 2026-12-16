// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Media.Animation/Timeline/Timeline.h"
#include "XamlProfiler.h"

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
        using TargetProperty = std::pair<weak_ref<Target>, mux::runtime::Property const*>;
        std::vector<TargetProperty> animation_targets(Root const&);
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
        std::shared_ptr<Playback> active;
        mux::runtime::tracker_ref<Animation::TimelineCollection> children{ tracking };
    };
}
