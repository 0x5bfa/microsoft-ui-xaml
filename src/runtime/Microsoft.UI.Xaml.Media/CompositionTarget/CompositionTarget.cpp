// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/RenderedEventArgs/RenderedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/RenderingEventArgs/RenderingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    using Manager = Hosting::implementation::WindowsXamlManager;
    using Island = Hosting::implementation::DesktopWindowXamlSource;
    using Clock = std::chrono::steady_clock;
    using Span = winrt::Windows::Foundation::TimeSpan;

    struct FrameClock : std::enable_shared_from_this<FrameClock>
    {
        event<CompositionTarget::Handler> rendering, lost;
        event<CompositionTarget::Completed> rendered;
        UI::Dispatching::DispatcherQueueTimer timer{ nullptr };
        Clock::time_point origin{ Clock::now() };
        bool active{};

        ~FrameClock() { if (timer) timer.Stop(); }

        void update()
        {
            if (!rendering && !rendered)
            {
                if (timer) timer.Stop();
                return;
            }
            if (!timer)
            {
                timer = Manager::current().queue.CreateTimer();
                timer.Interval(std::chrono::duration_cast<Span>(std::chrono::duration<double>(1.0 / 60)));
                timer.IsRepeating(true);
                timer.Tick([weak = weak_from_this()](auto const&, auto const&)
                {
                    if (auto clock = weak.lock()) clock->tick();
                });
            }
            if (!timer.IsRunning()) timer.Start();
        }

        void tick()
        {
            if (active || !Manager::GetForCurrentThread()) return;
            active = true;
            struct Reset { bool& active; ~Reset() { active = false; } } reset{ active };
            auto started = Clock::now();
            auto time = std::chrono::duration_cast<Span>(started - origin);
            if (rendering) rendering(nullptr, make<RenderingEventArgs>(time));
            if (!Manager::GetForCurrentThread()) return;
            // A single rendering callback may invalidate several islands on
            // this dispatcher. Finish their work before reporting Rendered.
            auto roots = Manager::current().roots;
            for (auto const& weak : roots)
            {
                if (auto root = weak.get())
                {
                    auto host = get_self<Island>(root)->host;
                    if (host && host->dirty) host->render();
                }
            }
            if (rendered && Manager::GetForCurrentThread())
                rendered(nullptr, make<RenderedEventArgs>(std::chrono::duration_cast<Span>(Clock::now() - started)));
        }
    };

    static std::shared_ptr<FrameClock> frames(bool create)
    {
        if (!create && !Manager::GetForCurrentThread()) return {};
        auto& clock = Manager::current().frames;
        if (!clock && create) clock = std::make_shared<FrameClock>();
        return clock;
    }

    event_token CompositionTarget::Rendering(Handler const& handler)
    {
        auto clock = frames(true);
        auto token = clock->rendering.add(handler);
        clock->update();
        return token;
    }

    void CompositionTarget::Rendering(event_token const& token) noexcept
    {
        if (auto clock = frames(false))
        {
            clock->rendering.remove(token);
            clock->update();
        }
    }

    event_token CompositionTarget::Rendered(Completed const& handler)
    {
        auto clock = frames(true);
        auto token = clock->rendered.add(handler);
        clock->update();
        return token;
    }

    void CompositionTarget::Rendered(event_token const& token) noexcept
    {
        if (auto clock = frames(false))
        {
            clock->rendered.remove(token);
            clock->update();
        }
    }

    event_token CompositionTarget::SurfaceContentsLost(Handler const& handler)
    {
        return frames(true)->lost.add(handler);
    }

    void CompositionTarget::SurfaceContentsLost(event_token const& token) noexcept
    {
        if (auto clock = frames(false)) clock->lost.remove(token);
    }

    UI::Composition::Compositor CompositionTarget::GetCompositorForCurrentThread()
    {
        return Manager::current().compositor;
    }

    void CompositionTarget::surface_lost()
    {
        if (auto clock = frames(false); clock && clock->lost) clock->lost(nullptr, nullptr);
    }
}
