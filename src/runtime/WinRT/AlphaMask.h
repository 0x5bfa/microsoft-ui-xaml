// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/WinRT/Host.h"

namespace mux::runtime
{
    struct AlphaMask
    {
        explicit AlphaMask(winrt::Microsoft::UI::Composition::Compositor const& compositor)
        {
            frame.container = compositor.CreateContainerVisual();
            source = compositor.CreateVisualSurface();
            source.SourceVisual(frame.container);
            auto alpha = compositor.CreateSurfaceBrush(source);
            alpha.Stretch(winrt::Microsoft::UI::Composition::CompositionStretch::Fill);
            brush = compositor.CreateMaskBrush();
            brush.Source(compositor.CreateColorBrush({ 255, 255, 255, 255 }));
            brush.Mask(alpha);
        }

        // An independent visual prevents a cycle when an element uses
        // its own alpha mask as the input to a composition shadow.
        template<class Draw>
        void update(Size size, float scale, Draw&& draw)
        {
            frame.container.Children().RemoveAll();
            frame.container.Size({ size.Width, size.Height });
            if (size.Width <= 0 || size.Height <= 0) return;
            source.SourceSize({ size.Width, size.Height });
            frame.scale = frame.scaleY = scale;
            draw(frame, Rect{ 0, 0, size.Width, size.Height }, 1.);
        }

        Surface frame;
        winrt::Microsoft::UI::Composition::CompositionVisualSurface source{ nullptr };
        winrt::Microsoft::UI::Composition::CompositionMaskBrush brush{ nullptr };
    };
}
