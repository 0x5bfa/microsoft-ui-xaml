// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/ContentControl/ContentControl.mux.h"
#include <winrt/Microsoft.UI.Windowing.h>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    // The private WinMD declares this interface separately from ContentControl.
    struct __declspec(uuid("2220A599-0AFB-52D5-BB27-54E25C4E0479")) IWindowChrome : ::IInspectable
    {
        virtual HRESULT __stdcall get_CaptionVisibility(Xaml::Visibility*) noexcept = 0;
    };

    struct WindowChrome : implements<WindowChrome, IWindowChrome, Controls::implementation::ContentControl, no_module_lock>
    {
        using Pixels = winrt::Windows::Graphics::RectInt32;
        hstring GetRuntimeClassName() const override { return L"Microsoft.UI.Xaml.WindowChrome"; }
        void initialize(UI::Windowing::AppWindow const&, std::weak_ptr<mux::runtime::Host> = {});
        void extend(bool);
        void disconnect();
        void OnContentChanged(Object const&, Object const&) override;
        void SetTitleBar(Xaml::UIElement const&);
        void refresh();
        static Xaml::DependencyProperty CaptionVisibilityProperty();
        HRESULT __stdcall get_CaptionVisibility(Xaml::Visibility*) noexcept override;

    private:
        void region(std::optional<Pixels>);
        UI::Windowing::AppWindow appWindow{ nullptr };
        mux::runtime::tracker_ref<Xaml::FrameworkElement> titleBar{ tracking };
        std::optional<Pixels> caption;
        event_token layout{}, loaded{}, unloaded{};
        bool styled{};
    };
}

namespace mux::runtime
{
    winrt::Windows::Foundation::IActivationFactory create_Microsoft_UI_Xaml_WindowChrome();
}
