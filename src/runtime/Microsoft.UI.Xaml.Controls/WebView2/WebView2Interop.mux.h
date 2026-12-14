// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.Web.WebView2.Core.h>
#include <eventtoken.h>

#if __has_include(<WebView2Interop.h>)
#pragma warning(push)
#pragma warning(disable: 28251)
#include <WebView2Interop.h>
#pragma warning(pop)
#else
// The metadata-only SDK import supplies the WinRT projection but no native
// headers. Keep the companion COM contracts in WebView2Interop.h vtable order.
namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct __declspec(uuid("ee503a63-c1e2-4fbf-8a4d-824e95f8bb13")) ICoreWebView2EnvironmentInterop : ::IUnknown
    {
        virtual HRESULT STDMETHODCALLTYPE GetAutomationProviderForWindow(HWND, ::IUnknown**) = 0;
    };

    struct __declspec(uuid("8e9922ce-9c80-42e6-bad7-fcebf291a495")) ICoreWebView2CompositionControllerInterop : ::IUnknown
    {
        virtual HRESULT STDMETHODCALLTYPE get_AutomationProvider(::IUnknown**) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_RootVisualTarget(::IUnknown**) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_RootVisualTarget(::IUnknown*) = 0;
    };

    struct __declspec(uuid("6b47bbe1-2480-4ff8-a5ba-69c2f0b868b3")) ICoreWebView2CompositionControllerInterop2 :
        ICoreWebView2CompositionControllerInterop
    {
        virtual HRESULT STDMETHODCALLTYPE DragEnter(::IDataObject*, DWORD, POINT, DWORD*) = 0;
        virtual HRESULT STDMETHODCALLTYPE DragLeave() = 0;
        virtual HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINT, DWORD*) = 0;
        virtual HRESULT STDMETHODCALLTYPE Drop(::IDataObject*, DWORD, POINT, DWORD*) = 0;
    };

    struct ICoreWebView2CompositionController;
    struct __declspec(uuid("8b8d9c7e-2f1a-4e6b-9d5a-3c8f7b9e1a2d")) ICoreWebView2DragStartingEventArgs : ::IUnknown
    {
        virtual HRESULT STDMETHODCALLTYPE get_AllowedDropEffects(DWORD*) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Data(::IDataObject**) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Handled(BOOL*) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_Handled(BOOL) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Position(POINT*) = 0;
    };

    struct __declspec(uuid("3b149321-83c3-5d1f-b03f-a42899bc1c15")) ICoreWebView2DragStartingEventHandler : ::IUnknown
    {
        virtual HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2CompositionController*, ICoreWebView2DragStartingEventArgs*) = 0;
    };

    struct __declspec(uuid("b211edcf-7ef3-44ad-8aed-4d3ef0af1813")) ICoreWebView2CompositionControllerInterop3 :
        ICoreWebView2CompositionControllerInterop2
    {
        virtual HRESULT STDMETHODCALLTYPE add_DragStarting(ICoreWebView2DragStartingEventHandler*, EventRegistrationToken*) = 0;
        virtual HRESULT STDMETHODCALLTYPE remove_DragStarting(EventRegistrationToken) = 0;
    };
}
#endif
