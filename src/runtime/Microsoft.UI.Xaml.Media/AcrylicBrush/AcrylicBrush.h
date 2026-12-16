// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.AcrylicBrush.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/MaterialResources.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct AcrylicBrush : generated::AcrylicBrushT<AcrylicBrush>
    {
        ~AcrylicBrush() { cancel_transition(); }
        static winrt::Windows::UI::Color DefaultTintColor() { return { 204, 255, 255, 255 }; }
        static void CoerceToZeroOneRange(double& value) { value = std::clamp(value, 0., 1.); }
        static void CoerceToZeroOneRange_Nullable(winrt::Windows::Foundation::IReference<double>& value)
        {
            if (value && (value.Value() < 0 || value.Value() > 1))
                value = std::clamp(value.Value(), 0., 1.);
        }
        static double DefaultTintOpacity() { return 1.; }
        static winrt::Windows::Foundation::TimeSpan DefaultTintTransitionDuration() { return std::chrono::milliseconds(500); }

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
