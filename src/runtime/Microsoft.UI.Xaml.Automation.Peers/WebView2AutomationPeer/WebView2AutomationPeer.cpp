// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/WebView2AutomationPeer/WebView2AutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WebView2/WebView2.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WebView2/WebView2Interop.mux.h"
#include <UIAutomationCore.h>
#include <UIAutomationCoreApi.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    WebView2::Peer WebView2::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::WebView2AutomationPeer>(get_strong().as<Controls::WebView2>());
    }

    com_ptr<::IUnknown> WebView2::provider(HWND window)
    {
        com_ptr<::IUnknown> result;
        if (!m_coreWebViewCompositionController) return result;
        while_open([&]
        {
            if (window)
            {
                auto environment = m_coreWebViewEnvironment.as<ICoreWebView2EnvironmentInterop>();
                auto hr = environment->GetAutomationProviderForWindow(window, result.put());
                if (hr != UIA_E_ELEMENTNOTAVAILABLE) check_hresult(hr);
            }
            else
            {
                auto interop = m_coreWebViewCompositionController.as<ICoreWebView2CompositionControllerInterop>();
                check_hresult(interop->get_AutomationProvider(result.put()));
            }
        });
        return result;
    }

    HWND STDMETHODCALLTYPE WebView2::GetComponentHwnd() noexcept
    {
        try
        {
            auto owner = host();
            if (!owner || !owner->window) return nullptr;
            auto current = provider();
            if (!current) return nullptr;
            HWND child{};
            while ((child = FindWindowExW(owner->window, child, L"Chrome_WidgetWin_0", nullptr)))
                if (provider(child) == current) return child;
        }
        catch (...) {}
        return nullptr;
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    // Resolve on each request. A browser-process restart gives the same XAML
    // peer a new controller, child window and provider.
    HRESULT STDMETHODCALLTYPE WebView2AutomationPeer::GetRawElementProviderSimple(::IRawElementProviderSimple** result) noexcept
    {
        if (!result) return E_POINTER;
        *result = nullptr;
        try
        {
            if (auto view = Owner().try_as<Controls::WebView2>())
                if (auto current = get_self<Controls::implementation::WebView2>(view)->provider())
                    current.try_as<::IRawElementProviderSimple>().copy_to(result);
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    }

    HRESULT STDMETHODCALLTYPE WebView2AutomationPeer::IsCorrectPeerForHwnd(HWND window, bool* result) noexcept
    {
        if (!result) return E_POINTER;
        *result = false;
        try
        {
            if (auto view = Owner().try_as<Controls::WebView2>(); window && view)
            {
                auto control = get_self<Controls::implementation::WebView2>(view);
                if (auto current = control->provider()) *result = control->provider(window) == current;
            }
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    }
}
