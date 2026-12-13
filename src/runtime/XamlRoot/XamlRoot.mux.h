// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/WinRT/Host.h"

#include "XamlRoot.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct XamlRoot : XamlRootT<XamlRoot>
    {
        using Dimensions = mux::runtime::Size;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Xaml::XamlRoot, Xaml::XamlRootChangedEventArgs>;
        Xaml::UIElement Content() { return content; }
        Dimensions Size() { return size; }
        double RasterizationScale() { return scale; }
        bool IsHostVisible() { return host && (!host->window || IsWindowVisible(host->window)); }
        event_token Changed(Handler const& handler) { return changed.add(handler); }
        void Changed(event_token const& token) noexcept { changed.remove(token); }
        UI::Content::ContentIslandEnvironment ContentIslandEnvironment() { return island ? island.Environment() : nullptr; }
        UI::Content::ContentCoordinateConverter CoordinateConverter() { return island ? island.CoordinateConverter() : nullptr; }
        UI::Content::ContentIsland ContentIsland() { return island; }
        UI::Content::ContentIsland island{ nullptr };
        event<Handler> changed;
        mux::runtime::Host* host{};
        Xaml::UIElement content{ nullptr };
        std::vector<weak_ref<Controls::Primitives::Popup>> popups;
        Dimensions size{};
        double scale{ 1 };
    };
}
