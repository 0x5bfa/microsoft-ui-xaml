// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MediaPlayerPresenter/MediaPlayerPresenter.h"
#include <winrt/Microsoft.UI.Composition.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace media = mux::runtime::media;

    MediaPlayerPresenter::~MediaPlayerPresenter()
    {
        power(false);
        if (retry) retry.Stop();
    }

    void MediaPlayerPresenter::power(bool playing)
    {
        if (playing == static_cast<bool>(powerRequest)) return;
        if (!playing)
        {
            PowerClearRequest(powerRequest.get(), PowerRequestDisplayRequired);
            PowerClearRequest(powerRequest.get(), PowerRequestSystemRequired);
            powerRequest.close();
            return;
        }
        REASON_CONTEXT reason{};
        reason.Version = POWER_REQUEST_CONTEXT_VERSION;
        reason.Flags = POWER_REQUEST_CONTEXT_SIMPLE_STRING;
        wchar_t text[] = L"Full window media playback";
        reason.Reason.SimpleReasonString = text;
        HANDLE request = PowerCreateRequest(&reason);
        if (request == INVALID_HANDLE_VALUE) return;
        powerRequest.attach(request);
        if (!PowerSetRequest(request, PowerRequestDisplayRequired) ||
            !PowerSetRequest(request, PowerRequestSystemRequired))
            powerRequest.close();
    }

    void MediaPlayerPresenter::release_surface()
    {
        if (video)
        {
            if (auto parent = video.Parent()) parent.Children().Remove(video);
            video = nullptr;
        }
        swapChain.close();
        crop = {};
        pixels = {};
    }

    void MediaPlayerPresenter::changing_root(bool live)
    {
        suspended = !live;
        connect_player();
    }

    void MediaPlayerPresenter::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key == &MediaPlayerDescriptor) connect_player();
        else if (&key == &IsFullWindowDescriptor || &key == &StretchDescriptor) refresh(false);
    }

    void MediaPlayerPresenter::connect_player()
    {
        auto version = ++revision;
        playback.reset();
        if (retry) retry.Stop();
        release_surface();
        auto player = MediaPlayer();
        if (player && !suspended)
        {
            auto handler = [queue = DispatcherQueue(), weak = get_weak(), version](media::Playback::Change change)
            {
                if (queue) queue.TryEnqueue([weak, version, change]
                {
                    auto target = weak.get();
                    if (!target || target->revision != version) return;
                    if (change == media::Playback::Change::Source) target->connect_player();
                    else target->refresh(change == media::Playback::Change::Video);
                });
            };
            try { playback = std::make_unique<media::Playback>(player, handler); }
            catch (hresult_error const&) { if (media::current_session(player)) throw; }
        }
        refresh(true);
    }

    void MediaPlayerPresenter::refresh(bool reset)
    {
        if (reset) firstFrame = false;
        bool active{};
        natural = {};
        if (playback && playback->session)
        {
            try
            {
                auto const& session = playback->session;
                auto state = session.PlaybackState();
                natural = { float(session.NaturalVideoWidth()), float(session.NaturalVideoHeight()) };
                // Initial buffering can precede the first frame. Once ready,
                // keep the frame visible over subsequent buffering intervals.
                firstFrame |= state == media::State::Playing || state == media::State::Paused;
                active = (state == media::State::Playing || state == media::State::Buffering) &&
                    IsFullWindow() && media::local_playback(playback->player);
            }
            catch (hresult_error const&) { natural = {}; }
        }
        bool hasVideo = natural.Width > 0 && natural.Height > 0;
        power(active && hasVideo && !suspended);
        if (reset || !hasVideo || !firstFrame) release_surface();
        InvalidateMeasure();
        if (auto element = owner.get(); element && !IsFullWindow()) element.InvalidateMeasure();
    }

    MediaPlayerPresenter::Size MediaPlayerPresenter::MeasureOverride(Size const& available)
    {
        auto target = IsFullWindow() ? nullptr : owner.get();
        float width = float(target ? target.Width() : Width());
        float height = float(target ? target.Height() : Height());
        if (!(width >= 0) && !(height >= 0))
        {
            if (Stretch() == Media::Stretch::None) return natural;
            width = std::isfinite(available.Width) ? available.Width : -1.f;
            height = std::isfinite(available.Height) ? available.Height : -1.f;
        }
        if (width >= 0 && height >= 0) return { width, height };
        if (width >= 0) return { width, natural.Width > 0 ? width * natural.Height / natural.Width : 0 };
        if (height >= 0) return { natural.Height > 0 ? height * natural.Width / natural.Height : 0, height };
        return natural;
    }

    void MediaPlayerPresenter::request_frame()
    {
        if (!retry)
        {
            auto queue = DispatcherQueue();
            if (!queue) return;
            retry = queue.CreateTimer();
            retry.IsRepeating(false);
            retry.Interval(std::chrono::milliseconds(33));
            retry.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto target = weak.get()) target->InvalidateMeasure();
            });
        }
        if (!retry.IsRunning()) retry.Start();
    }

    void MediaPlayerPresenter::paint(Surface& surface, Rect const& bounds, double)
    {
        if (!surface.container || !playback || !playback->session || !firstFrame) return;
        auto layout = media::video_layout({ bounds.Width, bounds.Height }, natural, Stretch());
        auto const& dest = layout.destination;
        if (dest.Width <= 0 || dest.Height <= 0) return;
        try
        {
            auto compositor = surface.container.Compositor();
            if (video && video.Compositor() != compositor) release_surface();
            if (crop != layout.source)
            {
                playback->session.NormalizedSourceRect(layout.source);
                crop = layout.source;
            }
            Size size{ float(std::ceil(dest.Width * surface.scale)), float(std::ceil(dest.Height * surface.scaleY)) };
            if (size != pixels)
            {
                playback->player.SetSurfaceSize(size);
                pixels = size;
            }
            if (!video)
            {
                auto chain = media::swap_chain(playback->player);
                if (!chain) return request_frame();
                UI::Composition::ICompositionSurface content{ nullptr };
                check_hresult(compositor.as<UI::Composition::ICompositorSwapChainInterop>()->
                    CreateCompositionSurfaceForHandle(chain.get(), &content));
                auto brush = compositor.CreateSurfaceBrush(content);
                brush.Stretch(UI::Composition::CompositionStretch::Fill);
                auto sprite = compositor.CreateSpriteVisual();
                sprite.Brush(brush);
                swapChain = std::move(chain);
                video = sprite;
            }
            video.Size({ dest.Width, dest.Height });
            video.Offset({ dest.X, dest.Y, 0 });
            surface.container.Children().InsertAtTop(video);
        }
        catch (hresult_error const& error)
        {
            release_surface();
            // Recover a newly created surface after device loss. A closed
            // player no longer produces frames and must not spin the UI thread.
            if (error.code() != RO_E_CLOSED && error.code() != E_ABORT &&
                error.code() != HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND) &&
                media::current_session(playback->player)) request_frame();
        }
    }

    Media::Stretch MediaPlayerPresenter::DefaultStretch() { return Media::Stretch::Uniform; }
}
