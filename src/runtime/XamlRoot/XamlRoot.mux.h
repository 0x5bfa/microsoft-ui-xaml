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
        Xaml::UIElement Content();
        void check_thread() const
        {
            if (thread != GetCurrentThreadId()) throw hresult_wrong_thread();
        }
        Dimensions Size() { check_thread(); return size; }
        double RasterizationScale() { check_thread(); return scale; }
        bool IsHostVisible()
        {
            check_thread();
            if (!host || host->closing) return false;
            if (island) return !island.IsClosed() && island.IsConnected() && island.IsSiteVisible();
            return !host->window || IsWindowVisible(host->window);
        }
        event_token Changed(Handler const& handler) { check_thread(); return changed.add(handler); }
        void Changed(event_token const& token) noexcept { changed.remove(token); }
        UI::Content::ContentIslandEnvironment ContentIslandEnvironment() { return ContentIsland() ? island.Environment() : nullptr; }
        UI::Content::ContentCoordinateConverter CoordinateConverter();
        mux::runtime::Rect popup_area(mux::runtime::Point);
        UI::Content::ContentIsland ContentIsland()
        {
            check_thread();
            return island && !island.IsClosed() ? island : nullptr;
        }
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
