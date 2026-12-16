// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Media.Playback.h>
#include "Controls.MediaPlayerPresenter.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaPlayerElement/Playback.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MediaPlayerPresenter : generated::MediaPlayerPresenterT<MediaPlayerPresenter>
    {
        static Media::Stretch DefaultStretch() { return Media::Stretch::Uniform; }
        ~MediaPlayerPresenter();
        weak_ref<Element> owner;
        Size MeasureOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        void changing_root(bool) override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        void connect_player();
        void refresh(bool reset);
        void release_surface();
        void power(bool);
        void request_frame();
        std::unique_ptr<mux::runtime::media::Playback> playback;
        uint64_t revision{};
        Size natural{}, pixels{};
        Rect crop{};
        bool firstFrame{}, suspended{};
        handle swapChain, powerRequest;
        UI::Composition::SpriteVisual video{ nullptr };
        UI::Dispatching::DispatcherQueueTimer retry{ nullptr };
    };
}
