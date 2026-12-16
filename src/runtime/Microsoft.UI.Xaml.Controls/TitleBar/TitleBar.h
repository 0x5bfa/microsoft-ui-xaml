// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TitleBar.mux.g.h"
#include <winrt/Microsoft.UI.Input.h>
#include <winrt/Microsoft.UI.Windowing.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TitleBar : generated::TitleBarT<TitleBar>
    {
        TitleBar();
        ~TitleBar();
        static bool DefaultIsBackButtonEnabled() { return true; }
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void update_state(bool transitions) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool live) override;
        void RecomputeDragRegions();
        static void SetIsDragRegion(Visual const&, winrt::Windows::Foundation::IReference<bool> const&);

    private:
        using Pixels = winrt::Windows::Graphics::RectInt32;
        using Kind = UI::Input::NonClientRegionKind;
        void button(bool back);
        void icon();
        void padding();
        void resized(float width);
        void attach_window();
        void disconnect() noexcept;
        void sync_title();
        void layout();
        void collect(Visual const&, bool);
        void unwatch();
        void regions(bool refreshIcon = false);
        void publish(Kind, std::vector<Pixels>&, std::vector<Pixels>, bool force = false);

        Controls::Button::Click_revoker backClick, paneClick;
        UI::Input::InputActivationListener::InputActivationChanged_revoker activationChanged;
        UI::Input::InputNonClientPointerSource::WindowRectChanged_revoker rectChanged;
        UI::Input::InputNonClientPointerSource pointer{ nullptr };
        UI::Input::InputActivationListener activation{ nullptr };
        UI::Windowing::AppWindow window{ nullptr };
        hstring originalTitle, appliedTitle;
        std::vector<std::pair<weak_ref<Visual>, int64_t>> watched;
        std::vector<weak_ref<Visual>> interactive;
        std::vector<Pixels> passthrough, icons;
        float compactWidth{};
        bool dirtyRegions{ true }, inactive{}, refreshing{};
    };
}
