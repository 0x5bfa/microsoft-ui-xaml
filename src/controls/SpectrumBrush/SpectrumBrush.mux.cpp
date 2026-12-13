// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/SpectrumBrush/SpectrumBrush.mux.h"
#include <winrt/Windows.Graphics.Effects.h>
#include <windows.graphics.effects.interop.h>
#include <d2d1effects_2.h>

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    namespace
    {
        namespace effects = winrt::Windows::Graphics::Effects;
        namespace interop = ABI::Windows::Graphics::Effects;

        // Expose the D2D cross-fade directly to Composition. Its animatable
        // weight can change without recreating either surface or the effect.
        struct SpectrumFade : implements<SpectrumFade, effects::IGraphicsEffect,
            effects::IGraphicsEffectSource, interop::IGraphicsEffectD2D1Interop>
        {
            hstring name{ L"Blend" };
            hstring Name() { return name; }
            void Name(hstring const& value) { name = value; }

            HRESULT __stdcall GetEffectId(GUID* id) noexcept override
            {
                *id = CLSID_D2D1CrossFade;
                return S_OK;
            }
            HRESULT __stdcall GetNamedPropertyMapping(LPCWSTR property, UINT* index,
                interop::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override
            {
                if (_wcsicmp(property, L"Weight")) return E_INVALIDARG;
                *index = D2D1_CROSSFADE_PROP_WEIGHT;
                *mapping = interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;
                return S_OK;
            }
            HRESULT __stdcall GetPropertyCount(UINT* count) noexcept override { *count = 1; return S_OK; }
            HRESULT __stdcall GetSourceCount(UINT* count) noexcept override { *count = 2; return S_OK; }
            HRESULT __stdcall GetProperty(UINT index, ABI::Windows::Foundation::IPropertyValue** value) noexcept override try
            {
                if (index != D2D1_CROSSFADE_PROP_WEIGHT) return E_INVALIDARG;
                auto weight = winrt::Windows::Foundation::PropertyValue::CreateSingle(1.f);
                *value = reinterpret_cast<ABI::Windows::Foundation::IPropertyValue*>(
                    detach_abi(weight.as<winrt::Windows::Foundation::IPropertyValue>()));
                return S_OK;
            }
            catch (...) { return to_hresult(); }

            HRESULT __stdcall GetSource(UINT index, interop::IGraphicsEffectSource** value) noexcept override try
            {
                if (index > 1) return E_INVALIDARG;
                UI::Composition::CompositionEffectSourceParameter source{ index ? L"MaxSurface" : L"MinSurface" };
                *value = reinterpret_cast<interop::IGraphicsEffectSource*>(detach_abi(source.as<effects::IGraphicsEffectSource>()));
                return S_OK;
            }
            catch (...) { return to_hresult(); }
        };
    }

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

        auto effect = CompositionBrush().try_as<UI::Composition::CompositionEffectBrush>();
        if (!effect)
        {
            auto compositor = Xaml::Media::CompositionTarget::GetCompositorForCurrentThread();
            if (!compositor) return;
            auto factory = compositor.CreateEffectFactory(make<SpectrumFade>(), { L"Blend.Weight" });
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
        effect.Properties().InsertScalar(L"Blend.Weight", static_cast<float>(std::clamp(MaxSurfaceOpacity(), 0., 1.)));
    }
}
