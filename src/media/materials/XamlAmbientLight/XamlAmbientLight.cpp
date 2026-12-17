// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Media.XamlAmbientLight.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    hstring XamlAmbientLight::GetId() { return L"Microsoft.UI.Xaml.Media.XamlAmbientLight"; }

    void XamlAmbientLight::OnConnected(Element const& element)
    {
            auto source = UI::Xaml::Hosting::ElementCompositionPreview::GetElementVisual(element).Compositor().CreateAmbientLight();
            source.Color(Color());
            CompositionLight(source);
        }

    void XamlAmbientLight::OnDisconnected(Element const&) { CompositionLight(nullptr); }

    void XamlAmbientLight::changed(Property const& key)
    {
            if (&key == &ColorDescriptor)
                if (auto light = CompositionLight().try_as<UI::Composition::AmbientLight>()) light.Color(Color());
        }
}
