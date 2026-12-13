// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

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
        void Stop();
        void Pause();
        void Resume();
        void Seek(Span const&);
        void SeekAlignedToLastTick(Span const& offset) { Seek(offset); }
        void SkipToFill();
        Animation::ClockState GetCurrentState();
        Span GetCurrentTime();
        static hstring GetTargetName(Item const& item) { return timeline(item).targetName; }
        static hstring GetTargetProperty(Item const& item) { return timeline(item).targetPath; }
        static void SetTargetName(Item const& item, hstring const& name) { timeline(item).targetName = name; }
        static void SetTargetProperty(Item const& item, hstring const& path) { timeline(item).targetPath = path; }
        static void SetTarget(Item const& item, Target const& target) { timeline(item).target = target; }
    private:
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
