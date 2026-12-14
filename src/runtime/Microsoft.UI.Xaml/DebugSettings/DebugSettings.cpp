// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "DebugSettings.mux.h"
#include "runtime/Microsoft.UI.Xaml/Application/Application.mux.h"
#include "runtime/Microsoft.UI.Xaml/BindingFailedEventArgs/BindingFailedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlResourceReferenceFailedEventArgs/XamlResourceReferenceFailedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void DebugSettings::binding_failed(hstring const& path, std::wstring_view member)
    {
        if (!IsDebuggerPresent()) return;
        auto app = Application::Current();
        if (!app) return;
        auto settings = app.DebugSettings();
        if (!settings.IsBindingTracingEnabled()) return;
        auto message = L"Binding failed for path '" + path + L"' on property '" + hstring(member) + L"'.";
        OutputDebugStringW(message.c_str());
        auto& handlers = get_self<DebugSettings>(settings)->m_BindingFailed;
        if (handlers) handlers(nullptr, make<BindingFailedEventArgs>(message));
    }

    void DebugSettings::resource_failed(hstring const& message)
    {
        auto app = Application::Current();
        if (!app) return;
        auto settings = app.DebugSettings();
        if (!settings.IsXamlResourceReferenceTracingEnabled()) return;
        OutputDebugStringW(message.c_str());
        auto& handlers = get_self<DebugSettings>(settings)->m_XamlResourceReferenceFailed;
        if (handlers) handlers(nullptr, make<XamlResourceReferenceFailedEventArgs>(message));
    }
}
