// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/AcrylicBrush/AcrylicBrush.h"
#include "xaml/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/MaterialEffects.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    using namespace std::chrono_literals;

    namespace
    {
        constexpr auto tintPath = L"TintColor.Color";
        constexpr auto luminosityPath = L"LuminosityColor.Color";
        constexpr auto opaquePath = L"OpaqueFallbackColor.Color";
        constexpr auto fallbackPath = L"FallbackColor.Color";
        constexpr auto fadePath = L"FadeInOut.Weight";

        effects::Color solid(effects::Color color)
        {
            color.A = 255;
            return color;
        }

        uint8_t channel(double value)
        {
            return value > 0 ? static_cast<uint8_t>(std::round(std::min(value, 255.))) : 0;
        }

        MaterialResources::Factory acrylic_factory(MaterialResources& resources, bool opaque, bool crossFade)
        {
            using namespace effects;
            auto& cached = resources.acrylic[(opaque ? 1 : 0) | (crossFade ? 2 : 0)];
            if (cached) return cached;

            std::vector<hstring> paths{ tintPath };
            Effect output = flood(L"TintColor");
            if (!opaque)
            {
                // Opaque pixels under the backdrop prevent transparent edges
                // from weakening the blur. Apply luminosity before the tint.
                paths.emplace_back(opaquePath);
                paths.emplace_back(luminosityPath);
                auto backdrop = composite(flood(L"OpaqueFallbackColor"), Parameter{ L"Backdrop" });
                auto blur = graph::make_gaussian_blur();
                blur.Name(L"Blur");
                blur.Source(backdrop);
                blur.BlurAmount(30.f);
                blur.BorderMode(graph::EffectBorderMode::Hard);

                // Preserve the original recipe's reversed Color/Luminosity
                // modes for the Direct2D blend implementation.
                auto luminosity = graph::make_blend();
                luminosity.Mode(graph::BlendEffectMode::Color);
                luminosity.Background(blur);
                luminosity.Foreground(flood(L"LuminosityColor"));

                auto tint = graph::make_blend();
                tint.Mode(graph::BlendEffectMode::Luminosity);
                tint.Background(luminosity);
                tint.Foreground(output);
                output = tint;
            }

            auto noise = graph::make_opacity();
            noise.Name(L"NoiseOpacity");
            noise.Source(tiled_noise());
            noise.Opacity(.02f);
            output = composite(output, noise);
            if (crossFade)
            {
                paths.emplace_back(fallbackPath);
                paths.emplace_back(fadePath);
                auto fade = graph::make_cross_fade();
                fade.Name(L"FadeInOut");
                fade.Source1(flood(L"FallbackColor"));
                fade.Source2(output);
                fade.Weight(1.f);
                output = fade;
            }
            cached = resources.compositor.CreateEffectFactory(output, paths);
            return cached;
        }
    }

    AcrylicBrush::Colors AcrylicBrush::colors()
    {
        auto tint = TintColor();
        auto luminosity = tint;
        auto alpha = tint.A * TintOpacity();
        if (auto opacity = TintLuminosityOpacity())
        {
            tint.A = channel(alpha);
            luminosity.A = channel(opacity.Value() * 255.);
        }
        else
        {
            // Map grey values from black through mid-grey to white to
            // .85, .90 and .45. Saturation gradually cancels the suppression.
            auto high = std::max({ tint.R, tint.G, tint.B });
            auto low = std::min({ tint.R, tint.G, tint.B });
            double v = high / 255.;
            double saturation = high ? 1. - double(low) / high : 0.;
            double suppression = (v > .5 ? .45 : .05) * std::abs(2. * v - 1.);
            tint.A = channel(alpha * (.90 - suppression * std::max(1. - 2. * saturation, 0.)));

            // Changing only HSV value scales all RGB components together.
            // Black has no hue or saturation, so clamping gives a neutral grey.
            double clamped = std::clamp(v, .125, .965);
            auto scale = [=](uint8_t component) { return channel(high ? component * clamped / v : 255. * clamped); };
            luminosity = { channel(channel(alpha) * .88 + 255. * .15), scale(tint.R), scale(tint.G), scale(tint.B) };
        }
        return { tint, luminosity };
    }

    void AcrylicBrush::OnConnected()
    {
        if (connected) return;
        materials.listen([weak = get_weak()] { if (auto current = weak.get()) current->update(); });
        connected = true;
        try { update(); }
        catch (...)
        {
            OnDisconnected();
            throw;
        }
    }

    void AcrylicBrush::OnDisconnected()
    {
        connected = usingAcrylic = false;
        cancel_transition();
        materials.reset();
        noise.set(nullptr);
        if (auto current = CompositionBrush())
        {
            CompositionBrush(nullptr);
            current.Close();
        }
    }

    void AcrylicBrush::cancel_transition()
    {
        ++generation;
        if (transitionBatch)
        {
            transitionBatch.Completed(completion);
            transitionBatch = nullptr;
            completion = {};
        }
        crossFading = false;
    }

    void AcrylicBrush::create(bool crossFade, bool force)
    {
        cancel_transition();
        if (!materials.resources) materials.resources = MaterialResources::acquire();
        auto& resources = *materials.resources;
        auto fallback = FallbackColor();
        if (!usingAcrylic && !force)
        {
            CompositionBrush(resources.compositor.CreateColorBrush(fallback));
            return;
        }

        auto [tint, luminosity] = colors();
        opaque = tint.A == 255;
        auto effect = acrylic_factory(resources, opaque, crossFade).CreateBrush();
        auto properties = effect.Properties();
        properties.InsertColor(tintPath, tint);
        if (!opaque)
        {
            effect.SetSourceParameter(L"Backdrop", resources.compositor.CreateBackdropBrush());
            properties.InsertColor(luminosityPath, luminosity);
            properties.InsertColor(opaquePath, solid(fallback));
        }
        noise.set(resources.noise());
        effect.SetSourceParameter(L"Noise", noise.get());
        if (crossFade) properties.InsertColor(fallbackPath, fallback);
        crossFading = crossFade;
        CompositionBrush(effect);
    }

    void AcrylicBrush::update()
    {
        if (!connected) return;
        auto& resources = *materials.resources;
        bool desired = !resources.disabled && !AlwaysUseFallback();
        auto current = CompositionBrush();
        if (!current || ((usingAcrylic || crossFading) &&
            (opaque != (colors().tint.A == 255) || noise.get() != resources.noise())))
        {
            usingAcrylic = desired;
            create(false);
        }
        else if (desired != usingAcrylic)
        {
            create(true, true);
            usingAcrylic = desired;
            auto compositor = resources.compositor;
            auto animation = compositor.CreateScalarKeyFrameAnimation();
            animation.Duration(resources.animations_enabled() ? 167ms : 1ms);
            animation.InsertKeyFrame(0, desired ? 0.f : 1.f);
            animation.InsertKeyFrame(1, desired ? 1.f : 0.f,
                compositor.CreateCubicBezierEasingFunction({ .5f, 0 }, { 0, .9f }));
            transitionBatch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
            // Scoped batches do not support the weak reference used by auto_revoke.
            completion = transitionBatch.Completed([weak = get_weak(), id = generation](auto const&, auto const&)
            {
                if (auto owner = weak.get(); owner && owner->connected && owner->generation == id)
                    owner->create(false);
            });
            CompositionBrush().StartAnimation(fadePath, animation);
            transitionBatch.End();
        }
    }

    void AcrylicBrush::animate(hstring const& path, Color color)
    {
        auto& resources = *materials.resources;
        auto animation = resources.compositor.CreateColorKeyFrameAnimation();
        auto duration = TintTransitionDuration();
        animation.Duration(resources.animations_enabled() && duration.count() > 0 ? duration : 1ms);
        animation.InsertKeyFrame(1, color);
        CompositionBrush().StartAnimation(path, animation);
    }

    void AcrylicBrush::changed(Property const& key)
    {
        if (connected)
        {
            if (&key == &AlwaysUseFallbackDescriptor) update();
            else if (&key == &FallbackColorDescriptor)
            {
                if (!opaque && (usingAcrylic || crossFading))
                    CompositionBrush().Properties().InsertColor(opaquePath, solid(FallbackColor()));
                if (crossFading) animate(fallbackPath, FallbackColor());
                else if (!usingAcrylic) animate(L"Color", FallbackColor());
            }
            else if ((usingAcrylic || crossFading) && (&key == &TintColorDescriptor ||
                &key == &TintOpacityDescriptor || &key == &TintLuminosityOpacityDescriptor))
            {
                auto [tint, luminosity] = colors();
                if (opaque != (tint.A == 255)) update();
                else
                {
                    if (&key != &TintLuminosityOpacityDescriptor) animate(tintPath, tint);
                    if (!opaque) animate(luminosityPath, luminosity);
                }
            }
        }
        Brush::changed(key);
    }

    AcrylicBrush::~AcrylicBrush() { cancel_transition(); }

    winrt::Windows::UI::Color AcrylicBrush::DefaultTintColor() { return { 204, 255, 255, 255 }; }

    void AcrylicBrush::CoerceToZeroOneRange(double& value) { value = std::clamp(value, 0., 1.); }

    void AcrylicBrush::CoerceToZeroOneRange_Nullable(winrt::Windows::Foundation::IReference<double>& value)
    {
        if (value && (value.Value() < 0 || value.Value() > 1))
            value = std::clamp(value.Value(), 0., 1.);
    }

    double AcrylicBrush::DefaultTintOpacity() { return 1.; }

    winrt::Windows::Foundation::TimeSpan AcrylicBrush::DefaultTintTransitionDuration() { return std::chrono::milliseconds(500); }
}
