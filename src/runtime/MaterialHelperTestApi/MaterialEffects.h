// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Graphics.Effects.h>
#include <windows.graphics.effects.interop.h>
#include <d2d1_1.h>
#include <d2d1effects_2.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation::effects
{
    namespace interop = ABI::Windows::Graphics::Effects;
    using Effect = winrt::Windows::Graphics::Effects::IGraphicsEffect;
    using Source = winrt::Windows::Graphics::Effects::IGraphicsEffectSource;
    using Value = winrt::Windows::Foundation::IPropertyValue;
    using Box = winrt::Windows::Foundation::PropertyValue;
    using Color = winrt::Windows::UI::Color;
    using Parameter = UI::Composition::CompositionEffectSourceParameter;

    // Describe the material graphs directly to Composition. Property and
    // source order matches the corresponding Direct2D effect definitions.
    struct Node : implements<Node, Effect, Source, interop::IGraphicsEffectD2D1Interop>
    {
        struct Property
        {
            wchar_t const* name;
            winrt::Windows::Foundation::IInspectable value;
            interop::GRAPHICS_EFFECT_PROPERTY_MAPPING mapping{ interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT };
        };

        GUID id;
        hstring name;
        std::vector<Source> inputs;
        std::vector<Property> values;

        Node(GUID const& type, std::initializer_list<Source> sources,
            std::initializer_list<Property> properties, hstring const& label) :
            id(type), name(label), inputs(sources), values(properties) {}

        hstring Name() { return name; }
        void Name(hstring const& value) { name = value; }
        HRESULT __stdcall GetEffectId(GUID* value) noexcept override { *value = id; return S_OK; }
        HRESULT __stdcall GetPropertyCount(UINT* count) noexcept override { *count = UINT(values.size()); return S_OK; }
        HRESULT __stdcall GetSourceCount(UINT* count) noexcept override { *count = UINT(inputs.size()); return S_OK; }

        HRESULT __stdcall GetNamedPropertyMapping(LPCWSTR property, UINT* index,
            interop::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override
        {
            for (UINT i = 0; i < values.size(); ++i)
                if (!_wcsicmp(property, values[i].name))
                {
                    *index = i;
                    *mapping = values[i].mapping;
                    return S_OK;
                }
            return E_INVALIDARG;
        }

        HRESULT __stdcall GetProperty(UINT index, ABI::Windows::Foundation::IPropertyValue** value) noexcept override try
        {
            if (index >= values.size()) return E_INVALIDARG;
            *value = reinterpret_cast<ABI::Windows::Foundation::IPropertyValue*>(detach_abi(values[index].value.as<Value>()));
            return S_OK;
        }
        catch (...) { return to_hresult(); }

        HRESULT __stdcall GetSource(UINT index, interop::IGraphicsEffectSource** value) noexcept override
        {
            if (index >= inputs.size()) return E_INVALIDARG;
            *value = reinterpret_cast<interop::IGraphicsEffectSource*>(detach_abi(Source{ inputs[index] }));
            return S_OK;
        }
    };

    inline Effect node(GUID const& type, std::initializer_list<Source> inputs,
        std::initializer_list<Node::Property> values = {}, hstring const& name = {})
    {
        return make<Node>(type, inputs, values, name);
    }

    inline Effect flood(hstring const& name, Color color = {})
    {
        float rgba[]{ color.R / 255.f, color.G / 255.f, color.B / 255.f, color.A / 255.f };
        return node(CLSID_D2D1Flood, {}, {
            { L"Color", Box::CreateSingleArray(rgba), interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR4 }
        }, name);
    }

    inline Effect composite(Source const& background, Source const& foreground,
        D2D1_COMPOSITE_MODE mode = D2D1_COMPOSITE_MODE_SOURCE_OVER)
    {
        return node(CLSID_D2D1Composite, { background, foreground }, { { L"Mode", Box::CreateUInt32(mode) } });
    }

    inline Effect tiled_noise()
    {
        return node(CLSID_D2D1Border, { Parameter{ L"Noise" } }, {
            { L"ExtendX", Box::CreateUInt32(D2D1_BORDER_EDGE_MODE_WRAP) },
            { L"ExtendY", Box::CreateUInt32(D2D1_BORDER_EDGE_MODE_WRAP) }
        });
    }
}
