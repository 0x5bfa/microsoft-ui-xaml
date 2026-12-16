// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.XamlLight.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct XamlLight : generated::XamlLightT<XamlLight>
    {
        using Element = Xaml::UIElement;
        using Light = UI::Composition::CompositionLight;
        static void AddTargetElement(hstring const&, Element const&);
        static void RemoveTargetElement(hstring const&, Element const&);
        static void AddTargetBrush(hstring const&, Media::Brush const&);
        static void RemoveTargetBrush(hstring const&, Media::Brush const&);
        Light CompositionLight() { return source.get(); }
        void CompositionLight(Light const&);
        virtual hstring GetId() { return {}; }
        virtual void OnConnected(Element const&) {}
        virtual void OnDisconnected(Element const&) {}
        void connect(Element const&, bool);
        void begin_frame();
        void target(Element const&);
        mux::runtime::tracker_ref<Light> source{ tracking };
        weak_ref<Element> owner;
        std::vector<UI::Composition::Visual> targets;
    };
}
