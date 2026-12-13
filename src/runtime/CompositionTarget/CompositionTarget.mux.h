// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.CompositionTarget.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct CompositionTarget : CompositionTargetT<CompositionTarget>
    {
        using Handler = winrt::Windows::Foundation::EventHandler<winrt::Windows::Foundation::IInspectable>;
        using Completed = winrt::Windows::Foundation::EventHandler<Media::RenderedEventArgs>;
        static event_token Rendering(Handler const&);
        static void Rendering(event_token const&) noexcept;
        static event_token Rendered(Completed const&);
        static void Rendered(event_token const&) noexcept;
        static event_token SurfaceContentsLost(Handler const&);
        static void SurfaceContentsLost(event_token const&) noexcept;
        static UI::Composition::Compositor GetCompositorForCurrentThread();
        static void surface_lost();
    };
}
