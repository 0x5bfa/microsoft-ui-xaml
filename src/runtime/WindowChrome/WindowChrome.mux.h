// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowChrome.mux.g.h"
#include <winrt/Microsoft.UI.Windowing.h>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowChrome : generated::WindowChromeT<WindowChrome>
    {
        using Pixels = winrt::Windows::Graphics::RectInt32;
        WindowChrome() = default;
        explicit WindowChrome(Xaml::Window const& parent);
        static Xaml::Visibility DefaultCaptionVisibility() { return Xaml::Visibility::Collapsed; }
        void initialize(UI::Windowing::AppWindow const&, std::weak_ptr<mux::runtime::Host> = {});
        void extend(bool);
        void disconnect();
        void OnContentChanged(Object const&, Object const&) override;
        void SetTitleBar(Xaml::UIElement const&);
        void refresh();

    private:
        void region(std::optional<Pixels>);
        UI::Windowing::AppWindow appWindow{ nullptr };
        mux::runtime::tracker_ref<Xaml::FrameworkElement> titleBar{ tracking };
        std::optional<Pixels> caption;
        event_token layout{}, loaded{}, unloaded{};
        bool styled{};
    };
}
