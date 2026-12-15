// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Media/MaterialHelperTestApi/MaterialHelperTestApi.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/MaterialResources.h"
#include "runtime/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/NoiseTexture.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include <winrt/Windows.System.Power.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <shcore.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    namespace
    {
        using Settings = winrt::Windows::UI::ViewManagement::UISettings;
        using Power = winrt::Windows::System::Power::PowerManager;
        using Capabilities = UI::Composition::CompositionCapabilities;
        using Manager = Hosting::implementation::WindowsXamlManager;

        thread_local bool simulateDisabled{};
        thread_local bool ignoreSpeed{};

        struct Resources : MaterialResources
        {
            Settings settings{ nullptr };
            Capabilities capabilities{ nullptr };
            Settings::AdvancedEffectsEnabledChanged_revoker transparency;
            std::optional<event_token> capability;
            Power::EnergySaverStatusChanged_revoker power;
            Xaml::XamlRoot::Changed_revoker resized;

            ~Resources()
            {
                if (capability) capabilities.Changed(*capability);
            }

            void initialize(Manager& manager, std::weak_ptr<Resources> weak)
            {
                compositor = manager.compositor;
                // Power and transparency notifications may originate on a worker.
                auto refresh = [queue = manager.queue, weak](auto const&, auto const&)
                {
                    queue.TryEnqueue([weak] { if (auto current = weak.lock()) current->update(); });
                };
                try
                {
                    settings = Settings();
                    transparency = settings.AdvancedEffectsEnabledChanged(auto_revoke, refresh);
                    capabilities = Capabilities();
                    // Lifted CompositionCapabilities does not support IWeakReferenceSource.
                    try { capability = capabilities.Changed(refresh); }
                    catch (hresult_error const&) { /* Change notifications may be unavailable. */ }
                    power = Power::EnergySaverStatusChanged(auto_revoke, refresh);
                    update();
                }
                catch (hresult_error const&)
                {
                    // Some hosts cannot activate the power or capabilities APIs.
                    disabled = true;
                }

                // Use the same rasterization scale as LoadedImageSurface.
                for (auto const& reference : manager.roots)
                {
                    auto island = reference.get();
                    if (!island) continue;
                    auto host = get_self<Hosting::implementation::DesktopWindowXamlSource>(island)->host;
                    if (!host || host->closing) continue;
                    scale = float(host->root.RasterizationScale());
                    resized = host->root.Changed(auto_revoke, [weak](Xaml::XamlRoot const& root, auto const&)
                    {
                        auto current = weak.lock();
                        float next = float(root.RasterizationScale());
                        if (!current || !(next > 0) || current->scale == next) return;
                        current->scale = next;
                        current->texture = nullptr;
                        current->image = nullptr;
                        current->changed();
                    });
                    break;
                }
            }

            void update()
            {
                bool fallback = true;
                try
                {
                    fallback = simulateDisabled || !power || !capabilities ||
                        (!ignoreSpeed && !capabilities.AreEffectsFast()) ||
                        Power::EnergySaverStatus() == winrt::Windows::System::Power::EnergySaverStatus::On ||
                        !Settings().AdvancedEffectsEnabled();
                }
                catch (hresult_error const&) { /* Keep fallback when policy cannot be read. */ }
                if (std::exchange(disabled, fallback) != fallback) changed();
            }
        };

        thread_local std::weak_ptr<Resources> cache;

        void change(bool& setting, bool value)
        {
            if (std::exchange(setting, value) != value)
                if (auto current = cache.lock()) current->update();
        }
    }

    std::shared_ptr<MaterialResources> MaterialResources::acquire()
    {
        auto& manager = Manager::current();
        auto current = cache.lock();
        if (!current || current->compositor != manager.compositor)
        {
            current = std::make_shared<Resources>();
            current->initialize(manager, current);
            cache = current;
        }
        return current;
    }

    bool MaterialResources::animations_enabled() const
    {
        try { return Settings().AnimationsEnabled(); }
        catch (hresult_error const&) { return false; }
    }

    MaterialResources::Surface MaterialResources::noise()
    {
        if (!texture)
        {
            com_ptr<::IStream> memory;
            memory.attach(SHCreateMemStream(reinterpret_cast<uint8_t const*>(noisePng), sizeof(noisePng) - 1));
            if (!memory) throw std::bad_alloc();
            using Stream = winrt::Windows::Storage::Streams::IRandomAccessStream;
            Stream stream{ nullptr };
            check_hresult(CreateRandomAccessStreamOverStream(memory.get(), BSOS_DEFAULT, guid_of<Stream>(), put_abi(stream)));
            image = Media::LoadedImageSurface::StartLoadFromStream(stream, { 256, 256 });
            auto brush = compositor.CreateSurfaceBrush(image);
            brush.Stretch(UI::Composition::CompositionStretch::None);
            brush.HorizontalAlignmentRatio(0);
            brush.VerticalAlignmentRatio(0);
            float inverse = scale > 0 ? 1.f / scale : 1.f;
            brush.Scale({ inverse, inverse });
            texture = brush;
        }
        return texture;
    }
}

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    namespace materials = UI::Xaml::Media::implementation;

    bool MaterialHelperTestApi::SimulateDisabledByPolicy() { return materials::simulateDisabled; }
    void MaterialHelperTestApi::SimulateDisabledByPolicy(bool value) { materials::change(materials::simulateDisabled, value); }
    bool MaterialHelperTestApi::IgnoreAreEffectsFast() { return materials::ignoreSpeed; }
    void MaterialHelperTestApi::IgnoreAreEffectsFast(bool value) { materials::change(materials::ignoreSpeed, value); }
}
