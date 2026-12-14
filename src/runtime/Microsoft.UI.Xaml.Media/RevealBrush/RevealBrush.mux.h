// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.RevealBrush.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/MaterialResources.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct RevealBrush : generated::RevealBrushT<RevealBrush>
    {
        static winrt::Windows::UI::Color DefaultColor() { return { 0, 255, 255, 255 }; }
        void connection_changed(Xaml::UIElement const&, bool) override;
        void OnConnected() override;
        void OnDisconnected() override;
        void changed(Property const&) override;

        bool fallback{}, ambientTarget{}, borderTarget{}, hoverTarget{};
        mux::runtime::tracker_ref<UI::Composition::CompositionSurfaceBrush> noise{ tracking };

    private:
        void update();
        void targets(bool);
        MaterialSubscription materials;
        bool border{}, hasBase{};
        ApplicationTheme targetTheme{};
    };
}
