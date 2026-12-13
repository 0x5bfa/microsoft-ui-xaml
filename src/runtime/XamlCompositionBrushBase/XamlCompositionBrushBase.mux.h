// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.XamlCompositionBrushBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct XamlCompositionBrushBase : generated::XamlCompositionBrushBaseT<XamlCompositionBrushBase>
    {
        UI::Composition::CompositionBrush CompositionBrush() { return brush.get(); }
        void CompositionBrush(UI::Composition::CompositionBrush const& value) { brush.set(value); }
        void OnConnected() {}
        void OnDisconnected() {}
        mux::runtime::tracker_ref<UI::Composition::CompositionBrush> brush{ tracking };
    };
}
