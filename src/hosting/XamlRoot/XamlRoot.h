// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/hosting/Host.h"

#include "XamlRoot.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct XamlRoot : XamlRootT<XamlRoot>
    {
        using Dimensions = mux::runtime::Size;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Xaml::XamlRoot, Xaml::XamlRootChangedEventArgs>;
        Xaml::UIElement Content();
        void check_thread() const;
        Dimensions Size();
        double RasterizationScale();
        bool IsHostVisible();
        event_token Changed(Handler const& handler);
        void Changed(event_token const& token) noexcept;
        UI::Content::ContentIslandEnvironment ContentIslandEnvironment();
        UI::Content::ContentCoordinateConverter CoordinateConverter();
        mux::runtime::Rect popup_area(mux::runtime::Point);
        UI::Content::ContentIsland ContentIsland();
        DWORD const thread{ GetCurrentThreadId() };
        UI::Content::ContentIsland island{ nullptr };
        weak_ref<Hosting::DesktopWindowXamlSource> source;
        Media::SystemBackdrop sourceBackdrop{ nullptr };
        uint64_t backdropGeneration{};
        std::optional<winrt::Windows::Graphics::PointInt32> screenOrigin;
        bool siteVisible{};
        event<Handler> changed;
        mux::runtime::Host* host{};
        Xaml::UIElement content{ nullptr };
        std::vector<weak_ref<Controls::Primitives::Popup>> popups;
        Dimensions size{};
        double scale{ 1 };
    };
}
