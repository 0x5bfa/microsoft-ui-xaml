// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.XamlAmbientLight.mux.g.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct XamlAmbientLight : generated::XamlAmbientLightT<XamlAmbientLight>
    {
        hstring GetId() override { return L"Microsoft.UI.Xaml.Media.XamlAmbientLight"; }
        void OnConnected(Element const& element) override
        {
            auto source = UI::Xaml::Hosting::ElementCompositionPreview::GetElementVisual(element).Compositor().CreateAmbientLight();
            source.Color(Color());
            CompositionLight(source);
        }
        void OnDisconnected(Element const&) override { CompositionLight(nullptr); }
        void changed(Property const& key) override
        {
            if (&key == &ColorDescriptor)
                if (auto light = CompositionLight().try_as<UI::Composition::AmbientLight>()) light.Color(Color());
        }
    };
}
