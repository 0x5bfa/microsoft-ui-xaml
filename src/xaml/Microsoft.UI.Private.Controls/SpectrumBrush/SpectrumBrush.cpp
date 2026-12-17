// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/SpectrumBrush/SpectrumBrush.h"
#include "xaml/Microsoft.UI.Private.Composition.Effects/CompositionEffects/CompositionEffects.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    void SpectrumBrush::OnConnected()
    {
        connected = true;
        update();
    }

    void SpectrumBrush::OnDisconnected()
    {
        connected = false;
        if (auto current = CompositionBrush())
        {
            CompositionBrush(nullptr);
            current.Close();
        }
    }

    void SpectrumBrush::replaced(Property const& key, Object const& old, Object const& next)
    {
        XamlCompositionBrushBase::replaced(key, old, next);
        if (&key == &MinSurfaceDescriptor || &key == &MaxSurfaceDescriptor)
        {
            // The two surfaces can arrive in either order.
            if (connected || (MinSurface() && MaxSurface())) OnConnected();
        }
        else if (&key == &MaxSurfaceOpacityDescriptor && connected) update();
    }

    void SpectrumBrush::update()
    {
        auto low = MinSurface();
        auto high = MaxSurface();
        if (!low || !high)
        {
            OnDisconnected();
            return;
        }

        auto weight = static_cast<float>(std::clamp(MaxSurfaceOpacity(), 0., 1.));
        auto effect = CompositionBrush().try_as<UI::Composition::CompositionEffectBrush>();
        if (!effect)
        {
            auto compositor = Xaml::Media::CompositionTarget::GetCompositorForCurrentThread();
            if (!compositor) return;
            auto blend = UI::Private::Composition::Effects::make_cross_fade();
            blend.Name(L"Blend");
            blend.Source1(UI::Composition::CompositionEffectSourceParameter{ L"MinSurface" });
            blend.Source2(UI::Composition::CompositionEffectSourceParameter{ L"MaxSurface" });
            blend.Weight(weight);
            auto factory = compositor.CreateEffectFactory(blend, { L"Blend.Weight" });
            effect = factory.CreateBrush();
            CompositionBrush(effect);
        }
        auto setSource = [&](hstring const& name, UI::Composition::ICompositionSurface const& surface)
        {
            if (auto existing = effect.GetSourceParameter(name).try_as<UI::Composition::CompositionSurfaceBrush>())
                existing.Surface(surface);
            else
                effect.SetSourceParameter(name, effect.Compositor().CreateSurfaceBrush(surface));
        };
        setSource(L"MinSurface", low);
        setSource(L"MaxSurface", high);
        effect.Properties().InsertScalar(L"Blend.Weight", weight);
    }

    double SpectrumBrush::DefaultMaxSurfaceOpacity() { return 1.0; }
}
