// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/RevealBrush/RevealBrush.mux.h"
#include "runtime/RevealBorderLight/RevealBorderLight.mux.h"
#include "runtime/RevealHoverLight/RevealHoverLight.mux.h"
#include "runtime/MaterialHelperTestApi/MaterialEffects.h"
#include <winrt/Microsoft.UI.Composition.Effects.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    namespace
    {
        using Border = UI::Private::Media::implementation::RevealBorderLight;
        using Hover = UI::Private::Media::implementation::RevealHoverLight;
        using Matrix = std::array<float, 20>;
        constexpr auto basePath = L"BaseColorEffect.Color";
        constexpr auto ambientId = L"Microsoft.UI.Xaml.Media.XamlAmbientLight";

        effects::Effect matrix(effects::Source const& input, Matrix const& values)
        {
            using namespace effects;
            return node(CLSID_D2D1ColorMatrix, { input }, {
                { L"ColorMatrix", Box::CreateSingleArray(values) },
                { L"AlphaMode", Box::CreateUInt32(D2D1_COLORMATRIX_ALPHA_MODE_STRAIGHT),
                    interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_COLORMATRIX_ALPHA_MODE },
                { L"ClampOutput", Box::CreateBoolean(false) }
            });
        }

        effects::Effect reveal_effect(bool border, bool inverted, bool hasBase)
        {
            using namespace effects;
            UI::Composition::Effects::SceneLightingEffect lighting;
            lighting.AmbientAmount(0);
            lighting.DiffuseAmount(.2f);
            lighting.SpecularAmount(0);
            lighting.SpecularShine(0);

            if (border)
            {
                // Double luminance for alpha and invert RGB in the light theme.
                float scale = inverted ? -2.f : 2.f;
                auto output = matrix(lighting, {
                    scale, 0, 0, 2 * .2125f,
                    0, scale, 0, 2 * .7154f,
                    0, 0, scale, 2 * .0721f,
                    0, 0, 0, 0,
                    0, 0, 0, 0
                });
                return hasBase ? composite(flood(L"BaseColorEffect"), output) : output;
            }

            // Mask the diffuse lighting with noise before adding the ambient
            // contribution. Inactive regions should not pick up the texture.
            auto noiseMask = matrix(tiled_noise(), {
                1, 0, 0, .15f,
                0, 1, 0, 0,
                0, 0, 1, 0,
                0, 0, 0, 0,
                0, 0, 0, .85f
            });
            auto masked = node(CLSID_D2D1AlphaMask, { lighting, noiseMask });
            auto ambient = flood(L"Ambient", { 255, 127, 127, 127 });
            auto illuminated = matrix(composite(ambient, masked, D2D1_COMPOSITE_MODE_PLUS), {
                1, 0, 0, .2125f,
                0, 1, 0, .7154f,
                0, 0, 1, .0721f,
                0, 0, 0, 0,
                0, 0, 0, 0
            });
            constexpr float coefficients[]{ -2, 2, 2, -1 };
            return node(CLSID_D2D1ArithmeticComposite, { illuminated, flood(L"BaseColorEffect") }, {
                { L"Coefficients", Box::CreateSingleArray(coefficients) },
                { L"ClampOutput", Box::CreateBoolean(false) }
            });
        }

        MaterialResources::Factory reveal_factory(MaterialResources& resources, bool border, bool inverted, bool hasBase)
        {
            auto& cached = resources.reveal[(border ? 1 : 0) | (inverted ? 2 : 0) | (hasBase ? 4 : 0)];
            if (!cached)
            {
                auto effect = reveal_effect(border, inverted, hasBase);
                cached = hasBase ? resources.compositor.CreateEffectFactory(effect, { basePath }) :
                    resources.compositor.CreateEffectFactory(effect);
            }
            return cached;
        }
    }

    void RevealBrush::connection_changed(Xaml::UIElement const& element, bool connected)
    {
        Border::attach(element, connected);
    }

    void RevealBrush::OnConnected()
    {
        if (materials.resources) return;
        border = !!get_strong().try_as<Media::RevealBorderBrush>();
        materials.listen([weak = get_weak()] { if (auto self = weak.get()) self->update(); });
        try { update(); }
        catch (...)
        {
            OnDisconnected();
            throw;
        }
    }

    void RevealBrush::OnDisconnected()
    {
        materials.reset();
        targets(false);
        noise.set(nullptr);
        if (auto brush = CompositionBrush())
        {
            CompositionBrush(nullptr);
            if (auto closable = brush.try_as<winrt::Windows::Foundation::IClosable>()) closable.Close();
        }
    }

    void RevealBrush::targets(bool active)
    {
        auto remove = [&](hstring const& id) { lightTargets.erase(id); };
        if (borderTarget) remove(Border::id(targetTheme));
        if (hoverTarget) remove(Hover::id);
        if (ambientTarget) remove(ambientId);
        borderTarget = active && border;
        hoverTarget = active && !border;
        ambientTarget = active;
        if (active)
        {
            targetTheme = TargetTheme();
            lightTargets.insert(ambientId);
            if (border) lightTargets.insert(Border::id(targetTheme));
            else lightTargets.insert(Hover::id);
        }
    }

    void RevealBrush::update()
    {
        if (!materials.resources) return;
        auto& resources = *materials.resources;
        fallback = materials.resources->reveal_disabled() || AlwaysUseFallback();
        targets(!fallback);
        if (fallback)
        {
            auto color = FallbackColor();
            if (color.A) CompositionBrush(resources.compositor.CreateColorBrush(color));
            else CompositionBrush(nullptr);
            return;
        }

        auto color = Color();
        hasBase |= color.A || color.R || color.G || color.B;
        bool inverted = border && targetTheme == ApplicationTheme::Light;
        auto effect = reveal_factory(resources, border, inverted, hasBase).CreateBrush();
        if (hasBase) effect.Properties().InsertColor(basePath, color);
        noise.set(resources.noise());
        if (!border) effect.SetSourceParameter(L"Noise", noise.get());
        CompositionBrush(effect);
    }

    void RevealBrush::changed(Property const& key)
    {
        if (&key == &AlwaysUseFallbackDescriptor || &key == &TargetThemeDescriptor ||
            &key == &ColorDescriptor || (&key == &FallbackColorDescriptor && fallback)) update();
        Brush::changed(key);
    }
}
