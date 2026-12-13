// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.module.g.h"

mux::runtime::BrushResource::Brush mux::runtime::BrushResource::publish()
{
    if (auto value = m_state->current.get()) return value;
    auto brush = winrt::make<xaml::Media::implementation::SolidColorBrush>(m_state);
    m_state->current = winrt::make_weak(brush);
    return brush;
}

extern "C" __declspec(dllexport) HRESULT __stdcall DllGetActivationFactory(HSTRING name, ::IActivationFactory** factory) noexcept
{
    if (!factory) return E_POINTER;
    *factory = nullptr;
    try
    {
        uint32_t length{};
        auto buffer = WindowsGetStringRawBuffer(name, &length);
        for (auto const& entry : mux::runtime::factories)
        {
            if (entry.name == std::wstring_view(buffer, length))
            {
                *factory = reinterpret_cast<::IActivationFactory*>(winrt::detach_abi(entry.create()));
                return S_OK;
            }
        }
        return CLASS_E_CLASSNOTAVAILABLE;
    }
    catch (...) { return winrt::to_hresult(); }
}
