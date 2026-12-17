// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "DebugSettings.h"
#include "xaml/Microsoft.UI.Xaml/Application/Application.h"
#include "xaml/Microsoft.UI.Xaml/BindingFailedEventArgs/BindingFailedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/XamlResourceReferenceFailedEventArgs/XamlResourceReferenceFailedEventArgs.h"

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

    bool DebugSettings::EnableFrameRateCounter() { return m_EnableFrameRateCounter; }

    void DebugSettings::EnableFrameRateCounter(bool value) { m_EnableFrameRateCounter = value; }

    bool DebugSettings::IsBindingTracingEnabled() { return m_IsBindingTracingEnabled; }

    void DebugSettings::IsBindingTracingEnabled(bool value) { m_IsBindingTracingEnabled = value; }

    bool DebugSettings::IsTextPerformanceVisualizationEnabled() { return m_IsTextPerformanceVisualizationEnabled; }

    void DebugSettings::IsTextPerformanceVisualizationEnabled(bool value) { m_IsTextPerformanceVisualizationEnabled = value; }

    bool DebugSettings::FailFastOnErrors() { return m_FailFastOnErrors; }

    void DebugSettings::FailFastOnErrors(bool value) { m_FailFastOnErrors = value; }

    bool DebugSettings::IsXamlResourceReferenceTracingEnabled() { return m_IsXamlResourceReferenceTracingEnabled; }

    void DebugSettings::IsXamlResourceReferenceTracingEnabled(bool value) { m_IsXamlResourceReferenceTracingEnabled = value; }

    Xaml::LayoutCycleTracingLevel DebugSettings::LayoutCycleTracingLevel() { return m_LayoutCycleTracingLevel; }

    void DebugSettings::LayoutCycleTracingLevel(Xaml::LayoutCycleTracingLevel const& value) { m_LayoutCycleTracingLevel = value; }

    Xaml::LayoutCycleDebugBreakLevel DebugSettings::LayoutCycleDebugBreakLevel() { return m_LayoutCycleDebugBreakLevel; }

    void DebugSettings::LayoutCycleDebugBreakLevel(Xaml::LayoutCycleDebugBreakLevel const& value) { m_LayoutCycleDebugBreakLevel = value; }
}
