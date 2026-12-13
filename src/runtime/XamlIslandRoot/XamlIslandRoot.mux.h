// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/Panel/Panel.mux.h"
#include "runtime/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    // microsoft.ui.xaml.private.idl is a separate contract, outside the public projection.
    struct __declspec(uuid("CD0AAD2E-663F-5034-9956-A05D886DD231")) IXamlIslandRoot : ::IInspectable
    {
        virtual HRESULT __stdcall get_Content(void**) noexcept = 0;
        virtual HRESULT __stdcall put_Content(void*) noexcept = 0;
        virtual HRESULT __stdcall get_FocusController(void**) noexcept = 0;
        virtual HRESULT __stdcall SetScreenOffsetOverride(winrt::Windows::Foundation::Point) noexcept = 0;
        virtual HRESULT __stdcall TrySetFocus(boolean*) noexcept = 0;
    };

    struct XamlIslandRoot : implements<XamlIslandRoot, IXamlIslandRoot, Controls::implementation::Panel, no_module_lock>
    {
        using Point = winrt::Windows::Foundation::Point;
        XamlIslandRoot();
        ~XamlIslandRoot();
        hstring GetRuntimeClassName() const override { return L"Microsoft.UI.Xaml.Hosting.XamlIslandRoot"; }
        void initialize(UI::WindowId parent = {});
        void close();
        void content(Xaml::UIElement const&);
        static com_ptr<IXamlIslandRoot> GetIslandFromElement(Xaml::DependencyObject const&);
        HRESULT __stdcall get_Content(void**) noexcept override;
        HRESULT __stdcall put_Content(void*) noexcept override;
        HRESULT __stdcall get_FocusController(void**) noexcept override;
        HRESULT __stdcall SetScreenOffsetOverride(Point) noexcept override;
        HRESULT __stdcall TrySetFocus(boolean*) noexcept override;
        Point screen_offset();
        com_ptr<DesktopWindowXamlSource> source;

    private:
        void connect_input();
        event_token navigation{}, connected{}, disconnected{};
        std::optional<Point> offset;
    };
}

namespace mux::runtime
{
    winrt::Windows::Foundation::IActivationFactory create_Microsoft_UI_Xaml_Hosting_XamlIslandRoot();
}
