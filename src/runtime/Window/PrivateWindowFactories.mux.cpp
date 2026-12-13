// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/WindowChrome/WindowChrome.mux.h"
#include "runtime/XamlIslandRoot/XamlIslandRoot.mux.h"
#include "runtime/WindowsXamlManager/WindowsXamlManager.mux.h"

namespace winrt::Microsoft::UI::Xaml::factory_implementation
{
    // ABI order and IIDs from microsoft.ui.xaml.private.winmd. The public
    // projection deliberately does not expose these contracts to app code.
    struct __declspec(uuid("408D23C4-D27C-5B3A-B9AE-377236F97BC8")) IWindowChromeFactory : ::IInspectable
    {
        virtual HRESULT __stdcall CreateInstance(void* parent, void** result) noexcept = 0;
    };

    struct __declspec(uuid("CD25DC5B-E7DD-5F88-B6A9-35ED253FA1DD")) IWindowChromeStatics : ::IInspectable
    {
        virtual HRESULT __stdcall get_CaptionVisibilityProperty(void** result) noexcept = 0;
    };

    struct WindowChrome : implements<WindowChrome, winrt::Windows::Foundation::IActivationFactory,
        IWindowChromeFactory, IWindowChromeStatics>
    {
        hstring GetRuntimeClassName() const override { return L"Microsoft.UI.Xaml.WindowChrome"; }

        [[noreturn]] mux::runtime::Object ActivateInstance() const
        {
            throw hresult_illegal_method_call(L"WindowChrome requires a parent Window.");
        }

        HRESULT __stdcall CreateInstance(void* parent, void** result) noexcept override try
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            if (!parent) throw hresult_invalid_argument();
            if (!Hosting::implementation::WindowsXamlManager::GetForCurrentThread()) throw hresult_wrong_thread();
            Xaml::Window window{ nullptr };
            copy_from_abi(window, parent);
            auto chrome = make_self<implementation::WindowChrome>();
            chrome->initialize(window.AppWindow());
            *result = chrome.as<implementation::IWindowChrome>().detach();
            return S_OK;
        }
        catch (...) { return to_hresult(); }

        HRESULT __stdcall get_CaptionVisibilityProperty(void** result) noexcept override try
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            *result = detach_abi(implementation::WindowChrome::CaptionVisibilityProperty());
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    };
}

namespace winrt::Microsoft::UI::Xaml::Hosting::factory_implementation
{
    struct __declspec(uuid("5E5E961B-7C76-5D2E-B809-FCB2CA17DA15")) IXamlIslandRootStatics : ::IInspectable
    {
        virtual HRESULT __stdcall GetIslandFromElement(void* element, void** result) noexcept = 0;
    };

    struct XamlIslandRoot : implements<XamlIslandRoot, winrt::Windows::Foundation::IActivationFactory, IXamlIslandRootStatics>
    {
        hstring GetRuntimeClassName() const override { return L"Microsoft.UI.Xaml.Hosting.XamlIslandRoot"; }

        mux::runtime::Object ActivateInstance() const
        {
            auto root = make_self<implementation::XamlIslandRoot>();
            root->initialize();
            return root.as<mux::runtime::Object>();
        }

        HRESULT __stdcall GetIslandFromElement(void* element, void** result) noexcept override try
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            if (!element) throw hresult_invalid_argument();
            Xaml::DependencyObject value{ nullptr };
            copy_from_abi(value, element);
            *result = implementation::XamlIslandRoot::GetIslandFromElement(value).detach();
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    };
}

namespace mux::runtime
{
    winrt::Windows::Foundation::IActivationFactory create_Microsoft_UI_Xaml_WindowChrome()
    {
        return winrt::make<xaml::factory_implementation::WindowChrome>();
    }

    winrt::Windows::Foundation::IActivationFactory create_Microsoft_UI_Xaml_Hosting_XamlIslandRoot()
    {
        return winrt::make<xaml::Hosting::factory_implementation::XamlIslandRoot>();
    }
}
