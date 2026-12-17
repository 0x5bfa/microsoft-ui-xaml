// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.XamlCompositionBrushBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct XamlCompositionBrushBase : generated::XamlCompositionBrushBaseT<XamlCompositionBrushBase>
    {
        UI::Composition::CompositionBrush CompositionBrush() { return brush.get(); }
        void CompositionBrush(UI::Composition::CompositionBrush const& value)
        {
            if (value == brush.get()) return;
            brush.set(value);
            invalidated(false);
        }
        virtual void OnConnected() {}
        virtual void OnDisconnected() {}

        // A single brush can supply multiple properties on one element and
        // can be shared by elements in different islands on this dispatcher.
        void connect(Xaml::UIElement const&, Property const&, bool);
        virtual void connection_changed(Xaml::UIElement const&, bool) {}

    private:
        struct Usage
        {
            weak_ref<Xaml::UIElement> element;
            int64_t token;
        };
        std::map<std::pair<void*, Property const*>, Usage> uses;
        mux::runtime::tracker_ref<UI::Composition::CompositionBrush> brush{ tracking };
    };
}
