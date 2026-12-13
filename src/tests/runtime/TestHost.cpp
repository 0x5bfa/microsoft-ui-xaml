// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/lifetime/Lifetime.h"

extern "C" HRESULT __stdcall DllGetActivationFactory(HSTRING, ::IActivationFactory**) noexcept;

namespace
{
    winrt::com_ptr<::IUnknown> root;
}

extern "C" __declspec(dllexport) HRESULT Factory(wchar_t const* name, GUID const* iid, void** result) noexcept
{
    try
    {
        winrt::hstring className{ name };
        winrt::com_ptr<::IActivationFactory> factory;
        winrt::check_hresult(DllGetActivationFactory(static_cast<HSTRING>(winrt::get_abi(className)), factory.put()));
        return factory->QueryInterface(*iid, result);
    }
    catch (...) { return winrt::to_hresult(); }
}

extern "C" __declspec(dllexport) void* NativeButton()
{
    return winrt::detach_abi(winrt::Microsoft::UI::Xaml::Controls::Button{});
}

extern "C" __declspec(dllexport) HRESULT Hold(::IUnknown* value) noexcept
{
    root.copy_from(value);
    return S_OK;
}

extern "C" __declspec(dllexport) void Drain()
{
    mux::runtime::drain_releases();
}

extern "C" __declspec(dllexport) void Close()
{
    mux::runtime::shutdown_thread();
    mux::runtime::release_identifiers();
}
