// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MapControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MapControl : generated::MapControlT<MapControl>
    {
        MapControl();
        ~MapControl();
        Visual default_content() override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        using Browser = Controls::WebView2;
        struct Observers;
        std::unique_ptr<Observers> observers;
        weak_ref<Browser> browser;
        Browser::WebMessageReceived_revoker received;
        Browser::CoreProcessFailed_revoker failed;
        Browser::NavigationStarting_revoker navigating;
        Browser::NavigationCompleted_revoker navigated;
        hstring document;
        uint32_t revision{};
        bool ready{}, refreshing{}, pending{};

        void disconnect();
        static fire_and_forget setup(weak_ref<MapControl>, Browser, hstring);
        void refresh();
        void receive(hstring const&);
        void error(hstring const&);
    };
}
