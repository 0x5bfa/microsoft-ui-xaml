// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Private.Composition.Effects/CompositionEffects/CompositionEffects.h"
#include <windows.graphics.effects.interop.h>
#include <d2d1_1.h>
#include <d2d1effects_2.h>
#include <array>
#include <bit>
#include <numbers>

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    namespace interop = ABI::Windows::Graphics::Effects;
    namespace numerics = winrt::Windows::Foundation::Numerics;
    using Input = winrt::Windows::Graphics::Effects::IGraphicsEffectSource;
    using Mapping = interop::GRAPHICS_EFFECT_PROPERTY_MAPPING;
    using Object = winrt::Windows::Foundation::IInspectable;
    using Box = winrt::Windows::Foundation::PropertyValue;
    using UIColor = winrt::Windows::UI::Color;
    using Vector2 = numerics::float2;
    using Vector3 = numerics::float3;
    using Matrix3x2 = numerics::float3x2;
    constexpr float pi = std::numbers::pi_v<float>;

    // Direct2D consumes the current property values in its native units.
    // Composition uses the same mapping when animating a named property.
    template<typename T>
    Object encode(T const& value, Mapping mapping)
    {
        if constexpr (std::is_same_v<T, float>)
        {
            return Box::CreateSingle(mapping == interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_RADIANS_TO_DEGREES
                ? value * (180.0f / pi) : value);
        }
        else if constexpr (std::is_same_v<T, bool>) return Box::CreateBoolean(value);
        else if constexpr (std::is_same_v<T, int32_t>) return Box::CreateInt32(value);
        else if constexpr (std::is_same_v<T, CanvasAlphaMode>)
        {
            switch (value)
            {
            case CanvasAlphaMode::Premultiplied: return Box::CreateUInt32(D2D1_COLORMATRIX_ALPHA_MODE_PREMULTIPLIED);
            case CanvasAlphaMode::Straight: return Box::CreateUInt32(D2D1_COLORMATRIX_ALPHA_MODE_STRAIGHT);
            default: throw hresult_invalid_argument();
            }
        }
        else if constexpr (std::is_enum_v<T>) return Box::CreateUInt32(static_cast<uint32_t>(value));
        else if constexpr (std::is_same_v<T, UIColor>)
        {
            float channels[]{ value.R / 255.f, value.G / 255.f, value.B / 255.f, value.A / 255.f };
            auto count = mapping == interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR3 ? 3 : 4;
            return Box::CreateSingleArray({ channels, channels + count });
        }
        else
        {
            static_assert(std::is_same_v<T, Vector2> || std::is_same_v<T, Vector3> ||
                std::is_same_v<T, Matrix3x2> || std::is_same_v<T, Matrix5x4> || std::is_same_v<T, std::array<float, 4>>);
            auto elements = std::bit_cast<std::array<float, sizeof(T) / sizeof(float)>>(value);
            return Box::CreateSingleArray(elements);
        }
    }

    template<class D, template<class, class...> class Projected, GUID const& Id, UINT SourceCount, UINT PropertyCount>
    struct EffectBase : Projected<D, interop::IGraphicsEffectD2D1Interop>
    {
        using Self = D;
        struct NamedProperty
        {
            wchar_t const* name;
            UINT index;
            Mapping mapping;
            Object (*read)(D const&, Mapping);
        };

        static constexpr std::array<NamedProperty, 0> mappings{};
        std::array<Input, SourceCount> sources{};
        hstring name;

        hstring Name() const { return name; }
        void Name(hstring const& value) { name = value; }

        HRESULT __stdcall GetEffectId(GUID* id) noexcept override
        {
            if (!id) return E_POINTER;
            *id = Id;
            return S_OK;
        }

        HRESULT __stdcall GetSourceCount(UINT* count) noexcept override
        {
            if (!count) return E_POINTER;
            *count = SourceCount;
            return S_OK;
        }

        HRESULT __stdcall GetSource(UINT index, interop::IGraphicsEffectSource** value) noexcept override
        {
            if (!value) return E_POINTER;
            *value = nullptr;
            if (index >= sources.size()) return E_INVALIDARG;
            *value = reinterpret_cast<interop::IGraphicsEffectSource*>(detach_abi(Input{ sources[index] }));
            return S_OK;
        }

        HRESULT __stdcall GetPropertyCount(UINT* count) noexcept override
        {
            if (!count) return E_POINTER;
            *count = PropertyCount;
            return S_OK;
        }

        HRESULT __stdcall GetNamedPropertyMapping(LPCWSTR property, UINT* index, Mapping* mapping) noexcept override
        {
            if (!property || !index || !mapping) return E_POINTER;
            for (auto const& entry : D::mappings)
            {
                if (_wcsicmp(property, entry.name) == 0)
                {
                    *index = entry.index;
                    *mapping = entry.mapping;
                    return S_OK;
                }
            }
            return E_INVALIDARG;
        }

        HRESULT __stdcall GetProperty(UINT index, ABI::Windows::Foundation::IPropertyValue** value) noexcept override try
        {
            if (!value) return E_POINTER;
            *value = nullptr;
            for (auto const& entry : D::mappings)
            {
                if (entry.index == index)
                {
                    Object boxed = entry.read(*static_cast<D const*>(this), entry.mapping);
                    *value = reinterpret_cast<ABI::Windows::Foundation::IPropertyValue*>(
                        detach_abi(boxed.as<winrt::Windows::Foundation::IPropertyValue>()));
                    return S_OK;
                }
            }
            return E_INVALIDARG;
        }
        catch (...) { return to_hresult(); }
    };

    inline bool valid_kernel(Vector2 const& value)
    {
        return value.x >= 0.01f && value.y >= 0.01f && value.x <= 100.0f && value.y <= 100.0f;
    }
}
