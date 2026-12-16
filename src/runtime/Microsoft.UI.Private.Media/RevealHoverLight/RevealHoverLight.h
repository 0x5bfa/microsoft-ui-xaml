// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.RevealHoverLight.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/MaterialResources.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct RevealHoverLight : generated::RevealHoverLightT<RevealHoverLight>
    {
        using State = UI::Xaml::Media::RevealBrushState;
        using Animation = UI::Composition::ExpressionAnimation;
        using Properties = UI::Composition::CompositionPropertySet;
        static constexpr auto id = L"Microsoft.UI.Xaml.Media.RevealHoverLight";
        hstring GetId() override { return id; }
        void OnConnected(Element const&) override;
        void OnDisconnected(Element const&) override;
        static void state_changed(Element const&);
        static inline thread_local float minSize{ 16 }, maxSize{ 512 };
        bool pressLight{}, on{}, pressed{}, pointerOver{};
        mux::runtime::tracker_ref<Animation> offset{ tracking };

    private:
        enum class Phase { Off, Hover, Pressing, FastRelease, SlowRelease };
        void refresh();
        void release(Element const&);
        void go(State);
        void transition(Phase);
        void position(bool);
        void pointer_pressed();
        Phase phase{ Phase::Off };
        bool centered{ true };
        event_token pointerToken{};
        UI::Xaml::Media::implementation::MaterialSubscription materials;
        mux::runtime::tracker_ref<Animation> angle{ tracking };
        mux::runtime::tracker_ref<Properties> pointer{ tracking }, properties{ tracking };
        UI::Composition::CompositionScopedBatch::Completed_revoker completion;
        uint64_t generation{};
    };
}
