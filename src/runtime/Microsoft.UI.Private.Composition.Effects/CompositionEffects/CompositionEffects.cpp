// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Composition.Effects/CompositionEffects/CompositionEffects.mux.h"
#include <windows.graphics.effects.interop.h>
#include <d2d1_1.h>
#include <d2d1effects_2.h>
#include <array>
#include <bit>
#include <numbers>

#include "Microsoft.UI.Private.Composition.Effects.AlphaMaskEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.ArithmeticCompositeEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.BlendEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.BorderEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.ColorMatrixEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.ColorSourceEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.CompositeStepEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.ContrastEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.CrossFadeEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.DistantDiffuseEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.DistantSpecularEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.ExposureEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.GammaTransferEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.GaussianBlurEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.GrayscaleEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.HueRotationEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.InvertEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.LinearTransferEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.LuminanceToAlphaEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.OpacityEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.PointDiffuseEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.PointSpecularEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.PosterizeEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.PremultiplyEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.SaturationEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.SepiaEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.SpotDiffuseEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.SpotSpecularEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.TemperatureAndTintEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.TintEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.Transform2DEffect.g.h"
#include "Microsoft.UI.Private.Composition.Effects.UnPremultiplyEffect.g.h"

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

    bool valid_kernel(Vector2 const& value)
    {
        return value.x >= 0.01f && value.y >= 0.01f && value.x <= 100.0f && value.y <= 100.0f;
    }

    // Keep WinRT accessors and the D2D mapping tables next to the defaults.
#define EFFECT_SOURCE(Name, Index) \
    Input Name() const { return sources[Index]; } \
    void Name(Input const& value) { sources[Index] = value; }

#define EFFECT_PROPERTY(Name, Type, Initial, Valid) \
    private: \
    Type m_##Name = Initial; \
    public: \
    Type Name() const { return m_##Name; } \
    void Name(Type const& value) \
    { \
        if (!(Valid)) throw hresult_invalid_argument(); \
        m_##Name = value; \
    } \
    static Object read_##Name(Self const& effect, Mapping mapping) { return encode(effect.Name(), mapping); }

#define EFFECT_READ(Name, Index, Conversion, Getter) \
    { L"" #Name, Index, interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_##Conversion, &read_##Getter }
#define EFFECT_MAP(Name, Index, Conversion) EFFECT_READ(Name, Index, Conversion, Name)

    struct AlphaMaskEffect : EffectBase<AlphaMaskEffect, AlphaMaskEffectT, CLSID_D2D1AlphaMask, 2, 0>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_SOURCE(Mask, 1)
    };

    struct ArithmeticCompositeEffect : EffectBase<ArithmeticCompositeEffect, ArithmeticCompositeEffectT, CLSID_D2D1ArithmeticComposite, 2, 2>
    {
        EFFECT_SOURCE(Source1, 0)
        EFFECT_SOURCE(Source2, 1)
        EFFECT_PROPERTY(MultiplyAmount, float, 1.0f, true)
        EFFECT_PROPERTY(Source1Amount, float, 0.0f, true)
        EFFECT_PROPERTY(Source2Amount, float, 0.0f, true)
        EFFECT_PROPERTY(Offset, float, 0.0f, true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static Object read_coefficients(Self const& effect, Mapping mapping)
        {
            return encode(std::array{ effect.MultiplyAmount(), effect.Source1Amount(),
                effect.Source2Amount(), effect.Offset() }, mapping);
        }

        static constexpr NamedProperty mappings[]{
            EFFECT_READ(MultiplyAmount, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORX, coefficients),
            EFFECT_READ(Source1Amount, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORY, coefficients),
            EFFECT_READ(Source2Amount, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORZ, coefficients),
            EFFECT_READ(Offset, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORW, coefficients),
            EFFECT_MAP(ClampOutput, D2D1_ARITHMETICCOMPOSITE_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };

    struct BlendEffect : EffectBase<BlendEffect, BlendEffectT, CLSID_D2D1Blend, 2, 1>
    {
        EFFECT_SOURCE(Background, 0)
        EFFECT_SOURCE(Foreground, 1)
        EFFECT_PROPERTY(Mode, BlendEffectMode, BlendEffectMode::Multiply, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Mode, D2D1_BLEND_PROP_MODE, DIRECT),
        };
    };

    struct BorderEffect : EffectBase<BorderEffect, BorderEffectT, CLSID_D2D1Border, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(ExtendX, CanvasEdgeBehavior, CanvasEdgeBehavior::Clamp, true)
        EFFECT_PROPERTY(ExtendY, CanvasEdgeBehavior, CanvasEdgeBehavior::Clamp, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(ExtendX, D2D1_BORDER_PROP_EDGE_MODE_X, DIRECT),
            EFFECT_MAP(ExtendY, D2D1_BORDER_PROP_EDGE_MODE_Y, DIRECT),
        };
    };

    struct ColorMatrixEffect : EffectBase<ColorMatrixEffect, ColorMatrixEffectT, CLSID_D2D1ColorMatrix, 1, 3>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(ColorMatrix, Matrix5x4, (Matrix5x4{
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1,
            0, 0, 0, 0 }), true)
        EFFECT_PROPERTY(AlphaMode, CanvasAlphaMode, CanvasAlphaMode::Premultiplied, value != CanvasAlphaMode::Ignore)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(ColorMatrix, D2D1_COLORMATRIX_PROP_COLOR_MATRIX, DIRECT),
            EFFECT_MAP(AlphaMode, D2D1_COLORMATRIX_PROP_ALPHA_MODE, COLORMATRIX_ALPHA_MODE),
            EFFECT_MAP(ClampOutput, D2D1_COLORMATRIX_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };

    struct ColorSourceEffect : EffectBase<ColorSourceEffect, ColorSourceEffectT, CLSID_D2D1Flood, 0, 1>
    {
        EFFECT_PROPERTY(Color, UIColor, (UIColor{ 255, 0, 0, 0 }), true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Color, D2D1_FLOOD_PROP_COLOR, COLOR_TO_VECTOR4),
        };
    };

    struct CompositeStepEffect : EffectBase<CompositeStepEffect, CompositeStepEffectT, CLSID_D2D1Composite, 2, 1>
    {
        EFFECT_SOURCE(Destination, 0)
        EFFECT_SOURCE(Source, 1)
        EFFECT_PROPERTY(Mode, CanvasComposite, CanvasComposite::SourceOver, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Mode, D2D1_COMPOSITE_PROP_MODE, DIRECT),
        };
    };

    struct ContrastEffect : EffectBase<ContrastEffect, ContrastEffectT, CLSID_D2D1Contrast, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Contrast, float, 0.0f, value >= -1.0f && value <= 1.0f)
        EFFECT_PROPERTY(ClampSource, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Contrast, D2D1_CONTRAST_PROP_CONTRAST, DIRECT),
            EFFECT_MAP(ClampSource, D2D1_CONTRAST_PROP_CLAMP_INPUT, DIRECT),
        };
    };

    struct CrossFadeEffect : EffectBase<CrossFadeEffect, CrossFadeEffectT, CLSID_D2D1CrossFade, 2, 1>
    {
        EFFECT_SOURCE(Source1, 0)
        EFFECT_SOURCE(Source2, 1)
        EFFECT_PROPERTY(Weight, float, 0.5f, value >= 0.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Weight, D2D1_CROSSFADE_PROP_WEIGHT, DIRECT),
        };
    };

    struct DistantDiffuseEffect : EffectBase<DistantDiffuseEffect, DistantDiffuseEffectT, CLSID_D2D1DistantDiffuse, 1, 7>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Azimuth, float, 0.0f, true)
        EFFECT_PROPERTY(Elevation, float, 0.0f, true)
        EFFECT_PROPERTY(DiffuseAmount, float, 1.0f, value >= 0.0f && value <= 10000.0f)
        EFFECT_PROPERTY(HeightMapScale, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LightColor, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(HeightMapKernelSize, Vector2, (Vector2{ 1.0f, 1.0f }), valid_kernel(value))
        EFFECT_PROPERTY(HeightMapInterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Azimuth, D2D1_DISTANTDIFFUSE_PROP_AZIMUTH, RADIANS_TO_DEGREES),
            EFFECT_MAP(Elevation, D2D1_DISTANTDIFFUSE_PROP_ELEVATION, RADIANS_TO_DEGREES),
            EFFECT_MAP(DiffuseAmount, D2D1_DISTANTDIFFUSE_PROP_DIFFUSE_CONSTANT, DIRECT),
            EFFECT_MAP(HeightMapScale, D2D1_DISTANTDIFFUSE_PROP_SURFACE_SCALE, DIRECT),
            EFFECT_MAP(LightColor, D2D1_DISTANTDIFFUSE_PROP_COLOR, COLOR_TO_VECTOR3),
            EFFECT_MAP(HeightMapKernelSize, D2D1_DISTANTDIFFUSE_PROP_KERNEL_UNIT_LENGTH, DIRECT),
            EFFECT_MAP(HeightMapInterpolationMode, D2D1_DISTANTDIFFUSE_PROP_SCALE_MODE, DIRECT),
        };
    };

    struct DistantSpecularEffect : EffectBase<DistantSpecularEffect, DistantSpecularEffectT, CLSID_D2D1DistantSpecular, 1, 8>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Azimuth, float, 0.0f, true)
        EFFECT_PROPERTY(Elevation, float, 0.0f, true)
        EFFECT_PROPERTY(SpecularExponent, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(SpecularAmount, float, 1.0f, value >= 0.0f && value <= 10000.0f)
        EFFECT_PROPERTY(HeightMapScale, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LightColor, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(HeightMapKernelSize, Vector2, (Vector2{ 1.0f, 1.0f }), valid_kernel(value))
        EFFECT_PROPERTY(HeightMapInterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Azimuth, D2D1_DISTANTSPECULAR_PROP_AZIMUTH, RADIANS_TO_DEGREES),
            EFFECT_MAP(Elevation, D2D1_DISTANTSPECULAR_PROP_ELEVATION, RADIANS_TO_DEGREES),
            EFFECT_MAP(SpecularExponent, D2D1_DISTANTSPECULAR_PROP_SPECULAR_EXPONENT, DIRECT),
            EFFECT_MAP(SpecularAmount, D2D1_DISTANTSPECULAR_PROP_SPECULAR_CONSTANT, DIRECT),
            EFFECT_MAP(HeightMapScale, D2D1_DISTANTSPECULAR_PROP_SURFACE_SCALE, DIRECT),
            EFFECT_MAP(LightColor, D2D1_DISTANTSPECULAR_PROP_COLOR, COLOR_TO_VECTOR3),
            EFFECT_MAP(HeightMapKernelSize, D2D1_DISTANTSPECULAR_PROP_KERNEL_UNIT_LENGTH, DIRECT),
            EFFECT_MAP(HeightMapInterpolationMode, D2D1_DISTANTSPECULAR_PROP_SCALE_MODE, DIRECT),
        };
    };

    struct ExposureEffect : EffectBase<ExposureEffect, ExposureEffectT, CLSID_D2D1Exposure, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Exposure, float, 0.0f, value >= -2.0f && value <= 2.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Exposure, D2D1_EXPOSURE_PROP_EXPOSURE_VALUE, DIRECT),
        };
    };

    struct GammaTransferEffect : EffectBase<GammaTransferEffect, GammaTransferEffectT, CLSID_D2D1GammaTransfer, 1, 17>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(RedAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(RedExponent, float, 1.0f, true)
        EFFECT_PROPERTY(RedOffset, float, 0.0f, true)
        EFFECT_PROPERTY(RedDisable, bool, false, true)
        EFFECT_PROPERTY(GreenAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(GreenExponent, float, 1.0f, true)
        EFFECT_PROPERTY(GreenOffset, float, 0.0f, true)
        EFFECT_PROPERTY(GreenDisable, bool, false, true)
        EFFECT_PROPERTY(BlueAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(BlueExponent, float, 1.0f, true)
        EFFECT_PROPERTY(BlueOffset, float, 0.0f, true)
        EFFECT_PROPERTY(BlueDisable, bool, false, true)
        EFFECT_PROPERTY(AlphaAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(AlphaExponent, float, 1.0f, true)
        EFFECT_PROPERTY(AlphaOffset, float, 0.0f, true)
        EFFECT_PROPERTY(AlphaDisable, bool, false, true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(RedAmplitude, D2D1_GAMMATRANSFER_PROP_RED_AMPLITUDE, DIRECT),
            EFFECT_MAP(RedExponent, D2D1_GAMMATRANSFER_PROP_RED_EXPONENT, DIRECT),
            EFFECT_MAP(RedOffset, D2D1_GAMMATRANSFER_PROP_RED_OFFSET, DIRECT),
            EFFECT_MAP(RedDisable, D2D1_GAMMATRANSFER_PROP_RED_DISABLE, DIRECT),
            EFFECT_MAP(GreenAmplitude, D2D1_GAMMATRANSFER_PROP_GREEN_AMPLITUDE, DIRECT),
            EFFECT_MAP(GreenExponent, D2D1_GAMMATRANSFER_PROP_GREEN_EXPONENT, DIRECT),
            EFFECT_MAP(GreenOffset, D2D1_GAMMATRANSFER_PROP_GREEN_OFFSET, DIRECT),
            EFFECT_MAP(GreenDisable, D2D1_GAMMATRANSFER_PROP_GREEN_DISABLE, DIRECT),
            EFFECT_MAP(BlueAmplitude, D2D1_GAMMATRANSFER_PROP_BLUE_AMPLITUDE, DIRECT),
            EFFECT_MAP(BlueExponent, D2D1_GAMMATRANSFER_PROP_BLUE_EXPONENT, DIRECT),
            EFFECT_MAP(BlueOffset, D2D1_GAMMATRANSFER_PROP_BLUE_OFFSET, DIRECT),
            EFFECT_MAP(BlueDisable, D2D1_GAMMATRANSFER_PROP_BLUE_DISABLE, DIRECT),
            EFFECT_MAP(AlphaAmplitude, D2D1_GAMMATRANSFER_PROP_ALPHA_AMPLITUDE, DIRECT),
            EFFECT_MAP(AlphaExponent, D2D1_GAMMATRANSFER_PROP_ALPHA_EXPONENT, DIRECT),
            EFFECT_MAP(AlphaOffset, D2D1_GAMMATRANSFER_PROP_ALPHA_OFFSET, DIRECT),
            EFFECT_MAP(AlphaDisable, D2D1_GAMMATRANSFER_PROP_ALPHA_DISABLE, DIRECT),
            EFFECT_MAP(ClampOutput, D2D1_GAMMATRANSFER_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };

    struct GaussianBlurEffect : EffectBase<GaussianBlurEffect, GaussianBlurEffectT, CLSID_D2D1GaussianBlur, 1, 3>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(BlurAmount, float, 3.0f, value >= 0.0f && value <= 250.0f)
        EFFECT_PROPERTY(Optimization, EffectOptimization, EffectOptimization::Balanced, true)
        EFFECT_PROPERTY(BorderMode, EffectBorderMode, EffectBorderMode::Soft, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(BlurAmount, D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, DIRECT),
            EFFECT_MAP(Optimization, D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, DIRECT),
            EFFECT_MAP(BorderMode, D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, DIRECT),
        };
    };

    struct GrayscaleEffect : EffectBase<GrayscaleEffect, GrayscaleEffectT, CLSID_D2D1Grayscale, 1, 0>
    {
        EFFECT_SOURCE(Source, 0)
    };

    struct HueRotationEffect : EffectBase<HueRotationEffect, HueRotationEffectT, CLSID_D2D1HueRotation, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Angle, float, 0.0f, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Angle, D2D1_HUEROTATION_PROP_ANGLE, RADIANS_TO_DEGREES),
        };
    };

    struct InvertEffect : EffectBase<InvertEffect, InvertEffectT, CLSID_D2D1Invert, 1, 0>
    {
        EFFECT_SOURCE(Source, 0)
    };

    struct LinearTransferEffect : EffectBase<LinearTransferEffect, LinearTransferEffectT, CLSID_D2D1LinearTransfer, 1, 13>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(RedOffset, float, 0.0f, true)
        EFFECT_PROPERTY(RedSlope, float, 1.0f, true)
        EFFECT_PROPERTY(RedDisable, bool, false, true)
        EFFECT_PROPERTY(GreenOffset, float, 0.0f, true)
        EFFECT_PROPERTY(GreenSlope, float, 1.0f, true)
        EFFECT_PROPERTY(GreenDisable, bool, false, true)
        EFFECT_PROPERTY(BlueOffset, float, 0.0f, true)
        EFFECT_PROPERTY(BlueSlope, float, 1.0f, true)
        EFFECT_PROPERTY(BlueDisable, bool, false, true)
        EFFECT_PROPERTY(AlphaOffset, float, 0.0f, true)
        EFFECT_PROPERTY(AlphaSlope, float, 1.0f, true)
        EFFECT_PROPERTY(AlphaDisable, bool, false, true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(RedOffset, D2D1_LINEARTRANSFER_PROP_RED_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(RedSlope, D2D1_LINEARTRANSFER_PROP_RED_SLOPE, DIRECT),
            EFFECT_MAP(RedDisable, D2D1_LINEARTRANSFER_PROP_RED_DISABLE, DIRECT),
            EFFECT_MAP(GreenOffset, D2D1_LINEARTRANSFER_PROP_GREEN_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(GreenSlope, D2D1_LINEARTRANSFER_PROP_GREEN_SLOPE, DIRECT),
            EFFECT_MAP(GreenDisable, D2D1_LINEARTRANSFER_PROP_GREEN_DISABLE, DIRECT),
            EFFECT_MAP(BlueOffset, D2D1_LINEARTRANSFER_PROP_BLUE_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(BlueSlope, D2D1_LINEARTRANSFER_PROP_BLUE_SLOPE, DIRECT),
            EFFECT_MAP(BlueDisable, D2D1_LINEARTRANSFER_PROP_BLUE_DISABLE, DIRECT),
            EFFECT_MAP(AlphaOffset, D2D1_LINEARTRANSFER_PROP_ALPHA_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(AlphaSlope, D2D1_LINEARTRANSFER_PROP_ALPHA_SLOPE, DIRECT),
            EFFECT_MAP(AlphaDisable, D2D1_LINEARTRANSFER_PROP_ALPHA_DISABLE, DIRECT),
            EFFECT_MAP(ClampOutput, D2D1_LINEARTRANSFER_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };

    struct LuminanceToAlphaEffect : EffectBase<LuminanceToAlphaEffect, LuminanceToAlphaEffectT, CLSID_D2D1LuminanceToAlpha, 1, 0>
    {
        EFFECT_SOURCE(Source, 0)
    };

    struct OpacityEffect : EffectBase<OpacityEffect, OpacityEffectT, CLSID_D2D1Opacity, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Opacity, float, 1.0f, value >= 0.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Opacity, D2D1_OPACITY_PROP_OPACITY, DIRECT),
        };
    };

    struct PointDiffuseEffect : EffectBase<PointDiffuseEffect, PointDiffuseEffectT, CLSID_D2D1PointDiffuse, 1, 6>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(LightPosition, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(DiffuseAmount, float, 1.0f, value >= 0.0f && value <= 10000.0f)
        EFFECT_PROPERTY(HeightMapScale, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LightColor, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(HeightMapKernelSize, Vector2, (Vector2{ 1.0f, 1.0f }), valid_kernel(value))
        EFFECT_PROPERTY(HeightMapInterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(LightPosition, D2D1_POINTDIFFUSE_PROP_LIGHT_POSITION, DIRECT),
            EFFECT_MAP(DiffuseAmount, D2D1_POINTDIFFUSE_PROP_DIFFUSE_CONSTANT, DIRECT),
            EFFECT_MAP(HeightMapScale, D2D1_POINTDIFFUSE_PROP_SURFACE_SCALE, DIRECT),
            EFFECT_MAP(LightColor, D2D1_POINTDIFFUSE_PROP_COLOR, COLOR_TO_VECTOR3),
            EFFECT_MAP(HeightMapKernelSize, D2D1_POINTDIFFUSE_PROP_KERNEL_UNIT_LENGTH, DIRECT),
            EFFECT_MAP(HeightMapInterpolationMode, D2D1_POINTDIFFUSE_PROP_SCALE_MODE, DIRECT),
        };
    };

    struct PointSpecularEffect : EffectBase<PointSpecularEffect, PointSpecularEffectT, CLSID_D2D1PointSpecular, 1, 7>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(LightPosition, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(SpecularExponent, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(SpecularAmount, float, 1.0f, value >= 0.0f && value <= 10000.0f)
        EFFECT_PROPERTY(HeightMapScale, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LightColor, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(HeightMapKernelSize, Vector2, (Vector2{ 1.0f, 1.0f }), valid_kernel(value))
        EFFECT_PROPERTY(HeightMapInterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(LightPosition, D2D1_POINTSPECULAR_PROP_LIGHT_POSITION, DIRECT),
            EFFECT_MAP(SpecularExponent, D2D1_POINTSPECULAR_PROP_SPECULAR_EXPONENT, DIRECT),
            EFFECT_MAP(SpecularAmount, D2D1_POINTSPECULAR_PROP_SPECULAR_CONSTANT, DIRECT),
            EFFECT_MAP(HeightMapScale, D2D1_POINTSPECULAR_PROP_SURFACE_SCALE, DIRECT),
            EFFECT_MAP(LightColor, D2D1_POINTSPECULAR_PROP_COLOR, COLOR_TO_VECTOR3),
            EFFECT_MAP(HeightMapKernelSize, D2D1_POINTSPECULAR_PROP_KERNEL_UNIT_LENGTH, DIRECT),
            EFFECT_MAP(HeightMapInterpolationMode, D2D1_POINTSPECULAR_PROP_SCALE_MODE, DIRECT),
        };
    };

    // The original interop reports one property but accepts all three channel indices.
    struct PosterizeEffect : EffectBase<PosterizeEffect, PosterizeEffectT, CLSID_D2D1Posterize, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(RedValueCount, int32_t, 4, value >= 2 && value <= 16)
        EFFECT_PROPERTY(GreenValueCount, int32_t, 4, value >= 2 && value <= 16)
        EFFECT_PROPERTY(BlueValueCount, int32_t, 4, value >= 2 && value <= 16)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(RedValueCount, D2D1_POSTERIZE_PROP_RED_VALUE_COUNT, DIRECT),
            EFFECT_MAP(GreenValueCount, D2D1_POSTERIZE_PROP_GREEN_VALUE_COUNT, DIRECT),
            EFFECT_MAP(BlueValueCount, D2D1_POSTERIZE_PROP_BLUE_VALUE_COUNT, DIRECT),
        };
    };

    struct PremultiplyEffect : EffectBase<PremultiplyEffect, PremultiplyEffectT, CLSID_D2D1Premultiply, 1, 0>
    {
        EFFECT_SOURCE(Source, 0)
    };

    struct SaturationEffect : EffectBase<SaturationEffect, SaturationEffectT, CLSID_D2D1Saturation, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Saturation, float, 0.5f, value >= 0.0f && value <= 2.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Saturation, D2D1_SATURATION_PROP_SATURATION, DIRECT),
        };
    };

    struct SepiaEffect : EffectBase<SepiaEffect, SepiaEffectT, CLSID_D2D1Sepia, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Intensity, float, 0.5f, value >= 0.0f && value <= 1.0f)
        EFFECT_PROPERTY(AlphaMode, CanvasAlphaMode, CanvasAlphaMode::Premultiplied, value != CanvasAlphaMode::Ignore)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Intensity, D2D1_SEPIA_PROP_INTENSITY, DIRECT),
            EFFECT_MAP(AlphaMode, D2D1_SEPIA_PROP_ALPHA_MODE, COLORMATRIX_ALPHA_MODE),
        };
    };

    struct SpotDiffuseEffect : EffectBase<SpotDiffuseEffect, SpotDiffuseEffectT, CLSID_D2D1SpotDiffuse, 1, 9>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(LightPosition, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(LightTarget, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(Focus, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LimitingConeAngle, float, pi / 2.0f, true)
        EFFECT_PROPERTY(DiffuseAmount, float, 1.0f, value >= 0.0f && value <= 10000.0f)
        EFFECT_PROPERTY(HeightMapScale, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LightColor, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(HeightMapKernelSize, Vector2, (Vector2{ 1.0f, 1.0f }), valid_kernel(value))
        EFFECT_PROPERTY(HeightMapInterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(LightPosition, D2D1_SPOTDIFFUSE_PROP_LIGHT_POSITION, DIRECT),
            EFFECT_MAP(LightTarget, D2D1_SPOTDIFFUSE_PROP_POINTS_AT, DIRECT),
            EFFECT_MAP(Focus, D2D1_SPOTDIFFUSE_PROP_FOCUS, DIRECT),
            EFFECT_MAP(LimitingConeAngle, D2D1_SPOTDIFFUSE_PROP_LIMITING_CONE_ANGLE, RADIANS_TO_DEGREES),
            EFFECT_MAP(DiffuseAmount, D2D1_SPOTDIFFUSE_PROP_DIFFUSE_CONSTANT, DIRECT),
            EFFECT_MAP(HeightMapScale, D2D1_SPOTDIFFUSE_PROP_SURFACE_SCALE, DIRECT),
            EFFECT_MAP(LightColor, D2D1_SPOTDIFFUSE_PROP_COLOR, COLOR_TO_VECTOR3),
            EFFECT_MAP(HeightMapKernelSize, D2D1_SPOTDIFFUSE_PROP_KERNEL_UNIT_LENGTH, DIRECT),
            EFFECT_MAP(HeightMapInterpolationMode, D2D1_SPOTDIFFUSE_PROP_SCALE_MODE, DIRECT),
        };
    };

    struct SpotSpecularEffect : EffectBase<SpotSpecularEffect, SpotSpecularEffectT, CLSID_D2D1SpotSpecular, 1, 10>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(LightPosition, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(LightTarget, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(Focus, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LimitingConeAngle, float, pi / 2.0f, true)
        EFFECT_PROPERTY(SpecularExponent, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(SpecularAmount, float, 1.0f, value >= 0.0f && value <= 10000.0f)
        EFFECT_PROPERTY(HeightMapScale, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LightColor, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(HeightMapKernelSize, Vector2, (Vector2{ 1.0f, 1.0f }), valid_kernel(value))
        EFFECT_PROPERTY(HeightMapInterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(LightPosition, D2D1_SPOTSPECULAR_PROP_LIGHT_POSITION, DIRECT),
            EFFECT_MAP(LightTarget, D2D1_SPOTSPECULAR_PROP_POINTS_AT, DIRECT),
            EFFECT_MAP(Focus, D2D1_SPOTSPECULAR_PROP_FOCUS, DIRECT),
            EFFECT_MAP(LimitingConeAngle, D2D1_SPOTSPECULAR_PROP_LIMITING_CONE_ANGLE, RADIANS_TO_DEGREES),
            EFFECT_MAP(SpecularExponent, D2D1_SPOTSPECULAR_PROP_SPECULAR_EXPONENT, DIRECT),
            EFFECT_MAP(SpecularAmount, D2D1_SPOTSPECULAR_PROP_SPECULAR_CONSTANT, DIRECT),
            EFFECT_MAP(HeightMapScale, D2D1_SPOTSPECULAR_PROP_SURFACE_SCALE, DIRECT),
            EFFECT_MAP(LightColor, D2D1_SPOTSPECULAR_PROP_COLOR, COLOR_TO_VECTOR3),
            EFFECT_MAP(HeightMapKernelSize, D2D1_SPOTSPECULAR_PROP_KERNEL_UNIT_LENGTH, DIRECT),
            EFFECT_MAP(HeightMapInterpolationMode, D2D1_SPOTSPECULAR_PROP_SCALE_MODE, DIRECT),
        };
    };

    struct TemperatureAndTintEffect : EffectBase<TemperatureAndTintEffect, TemperatureAndTintEffectT, CLSID_D2D1TemperatureTint, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Temperature, float, 0.0f, value >= -1.0f && value <= 1.0f)
        EFFECT_PROPERTY(Tint, float, 0.0f, value >= -1.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Temperature, D2D1_TEMPERATUREANDTINT_PROP_TEMPERATURE, DIRECT),
            EFFECT_MAP(Tint, D2D1_TEMPERATUREANDTINT_PROP_TINT, DIRECT),
        };
    };

    struct TintEffect : EffectBase<TintEffect, TintEffectT, CLSID_D2D1Tint, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Color, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Color, D2D1_TINT_PROP_COLOR, COLOR_TO_VECTOR4),
            EFFECT_MAP(ClampOutput, D2D1_TINT_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };

    struct Transform2DEffect : EffectBase<Transform2DEffect, Transform2DEffectT, CLSID_D2D12DAffineTransform, 1, 4>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(InterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)
        EFFECT_PROPERTY(BorderMode, EffectBorderMode, EffectBorderMode::Soft, true)
        EFFECT_PROPERTY(TransformMatrix, Matrix3x2, (Matrix3x2{ 1, 0, 0, 1, 0, 0 }), true)
        EFFECT_PROPERTY(Sharpness, float, 0.0f, value >= 0.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(InterpolationMode, D2D1_2DAFFINETRANSFORM_PROP_INTERPOLATION_MODE, DIRECT),
            EFFECT_MAP(BorderMode, D2D1_2DAFFINETRANSFORM_PROP_BORDER_MODE, DIRECT),
            EFFECT_MAP(TransformMatrix, D2D1_2DAFFINETRANSFORM_PROP_TRANSFORM_MATRIX, DIRECT),
            EFFECT_MAP(Sharpness, D2D1_2DAFFINETRANSFORM_PROP_SHARPNESS, DIRECT),
        };
    };

    struct UnPremultiplyEffect : EffectBase<UnPremultiplyEffect, UnPremultiplyEffectT, CLSID_D2D1UnPremultiply, 1, 0>
    {
        EFFECT_SOURCE(Source, 0)
    };

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
}

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    AlphaMaskEffect make_alpha_mask() { return winrt::make<implementation::AlphaMaskEffect>(); }
    ArithmeticCompositeEffect make_arithmetic_composite() { return winrt::make<implementation::ArithmeticCompositeEffect>(); }
    BlendEffect make_blend() { return winrt::make<implementation::BlendEffect>(); }
    BorderEffect make_border() { return winrt::make<implementation::BorderEffect>(); }
    ColorMatrixEffect make_color_matrix() { return winrt::make<implementation::ColorMatrixEffect>(); }
    ColorSourceEffect make_color_source() { return winrt::make<implementation::ColorSourceEffect>(); }
    CompositeStepEffect make_composite_step() { return winrt::make<implementation::CompositeStepEffect>(); }
    ContrastEffect make_contrast() { return winrt::make<implementation::ContrastEffect>(); }
    CrossFadeEffect make_cross_fade() { return winrt::make<implementation::CrossFadeEffect>(); }
    DistantDiffuseEffect make_distant_diffuse() { return winrt::make<implementation::DistantDiffuseEffect>(); }
    DistantSpecularEffect make_distant_specular() { return winrt::make<implementation::DistantSpecularEffect>(); }
    ExposureEffect make_exposure() { return winrt::make<implementation::ExposureEffect>(); }
    GammaTransferEffect make_gamma_transfer() { return winrt::make<implementation::GammaTransferEffect>(); }
    GaussianBlurEffect make_gaussian_blur() { return winrt::make<implementation::GaussianBlurEffect>(); }
    GrayscaleEffect make_grayscale() { return winrt::make<implementation::GrayscaleEffect>(); }
    HueRotationEffect make_hue_rotation() { return winrt::make<implementation::HueRotationEffect>(); }
    InvertEffect make_invert() { return winrt::make<implementation::InvertEffect>(); }
    LinearTransferEffect make_linear_transfer() { return winrt::make<implementation::LinearTransferEffect>(); }
    LuminanceToAlphaEffect make_luminance_to_alpha() { return winrt::make<implementation::LuminanceToAlphaEffect>(); }
    OpacityEffect make_opacity() { return winrt::make<implementation::OpacityEffect>(); }
    PointDiffuseEffect make_point_diffuse() { return winrt::make<implementation::PointDiffuseEffect>(); }
    PointSpecularEffect make_point_specular() { return winrt::make<implementation::PointSpecularEffect>(); }
    PosterizeEffect make_posterize() { return winrt::make<implementation::PosterizeEffect>(); }
    PremultiplyEffect make_premultiply() { return winrt::make<implementation::PremultiplyEffect>(); }
    SaturationEffect make_saturation() { return winrt::make<implementation::SaturationEffect>(); }
    SepiaEffect make_sepia() { return winrt::make<implementation::SepiaEffect>(); }
    SpotDiffuseEffect make_spot_diffuse() { return winrt::make<implementation::SpotDiffuseEffect>(); }
    SpotSpecularEffect make_spot_specular() { return winrt::make<implementation::SpotSpecularEffect>(); }
    TemperatureAndTintEffect make_temperature_and_tint() { return winrt::make<implementation::TemperatureAndTintEffect>(); }
    TintEffect make_tint() { return winrt::make<implementation::TintEffect>(); }
    Transform2DEffect make_transform_2d() { return winrt::make<implementation::Transform2DEffect>(); }
    UnPremultiplyEffect make_un_premultiply() { return winrt::make<implementation::UnPremultiplyEffect>(); }
}
