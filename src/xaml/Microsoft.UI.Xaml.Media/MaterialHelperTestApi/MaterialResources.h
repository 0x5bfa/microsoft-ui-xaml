// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    // A single UI thread shares a compositor. The last consumer releases the
    // factories, noise texture and system event handlers with that compositor.
    struct MaterialResources
    {
        using Compositor = UI::Composition::Compositor;
        using Factory = UI::Composition::CompositionEffectFactory;
        using Surface = UI::Composition::CompositionSurfaceBrush;
        static std::shared_ptr<MaterialResources> acquire();
        virtual ~MaterialResources() = default;

        Compositor compositor{ nullptr };
        bool disabled{ true };
        event<delegate<>> changed;
        std::array<Factory, 4> acrylic{ nullptr, nullptr, nullptr, nullptr };
        std::array<Factory, 8> reveal{ nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
        Surface noise();
        bool animations_enabled() const;

        // DCPP bug 24355584. WinUI 3 keeps Reveal disabled independently
        // of the acrylic policy, including the IgnoreAreEffectsFast override.
        static constexpr bool revealSupported = false;
        bool reveal_disabled() const { return !revealSupported || disabled; }

    protected:
        Media::LoadedImageSurface image{ nullptr };
        Surface texture{ nullptr };
        float scale{ 1 };
    };

    struct MaterialSubscription
    {
        std::shared_ptr<MaterialResources> resources;
        event_token token{};
        void listen(delegate<> const& callback)
        {
            reset();
            resources = MaterialResources::acquire();
            token = resources->changed.add(callback);
        }
        void reset()
        {
            if (resources && token.value) resources->changed.remove(token);
            token = {};
            resources.reset();
        }
        ~MaterialSubscription() { reset(); }
    };
}
