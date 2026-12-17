// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.AcrylicBrush.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/MaterialResources.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct AcrylicBrush : generated::AcrylicBrushT<AcrylicBrush>
    {
        ~AcrylicBrush();
        static winrt::Windows::UI::Color DefaultTintColor();
        static void CoerceToZeroOneRange(double& value);
        static void CoerceToZeroOneRange_Nullable(winrt::Windows::Foundation::IReference<double>& value);
        static double DefaultTintOpacity();
        static winrt::Windows::Foundation::TimeSpan DefaultTintTransitionDuration();

        void OnConnected() override;
        void OnDisconnected() override;
        void changed(Property const&) override;
        void create(bool crossFade, bool force = false);
        bool usingAcrylic{};
        mux::runtime::tracker_ref<UI::Composition::CompositionSurfaceBrush> noise{ tracking };

    private:
        using Color = winrt::Windows::UI::Color;
        struct Colors { Color tint, luminosity; };
        Colors colors();
        void update();
        void animate(hstring const&, Color);
        void cancel_transition();
        bool connected{}, opaque{}, crossFading{};
        MaterialSubscription materials;
        UI::Composition::CompositionScopedBatch transitionBatch{ nullptr };
        event_token completion{};
        uint64_t generation{};
    };
}
