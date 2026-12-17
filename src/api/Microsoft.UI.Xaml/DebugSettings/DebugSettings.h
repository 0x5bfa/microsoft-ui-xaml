// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DebugSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DebugSettings : generated::DebugSettingsT<DebugSettings>
    {
        bool EnableFrameRateCounter() { return m_EnableFrameRateCounter; }
        void EnableFrameRateCounter(bool value) { m_EnableFrameRateCounter = value; }
        bool m_EnableFrameRateCounter{};
        bool IsBindingTracingEnabled() { return m_IsBindingTracingEnabled; }
        void IsBindingTracingEnabled(bool value) { m_IsBindingTracingEnabled = value; }
        bool m_IsBindingTracingEnabled{ true };
        static void binding_failed(hstring const& path, std::wstring_view member);
        static void resource_failed(hstring const& message);
        bool IsTextPerformanceVisualizationEnabled() { return m_IsTextPerformanceVisualizationEnabled; }
        void IsTextPerformanceVisualizationEnabled(bool value) { m_IsTextPerformanceVisualizationEnabled = value; }
        bool m_IsTextPerformanceVisualizationEnabled{};
        bool FailFastOnErrors() { return m_FailFastOnErrors; }
        void FailFastOnErrors(bool value) { m_FailFastOnErrors = value; }
        bool m_FailFastOnErrors{};
        bool IsXamlResourceReferenceTracingEnabled() { return m_IsXamlResourceReferenceTracingEnabled; }
        void IsXamlResourceReferenceTracingEnabled(bool value) { m_IsXamlResourceReferenceTracingEnabled = value; }
        bool m_IsXamlResourceReferenceTracingEnabled{};
        Xaml::LayoutCycleTracingLevel LayoutCycleTracingLevel() { return m_LayoutCycleTracingLevel; }
        void LayoutCycleTracingLevel(Xaml::LayoutCycleTracingLevel const& value) { m_LayoutCycleTracingLevel = value; }
        Xaml::LayoutCycleTracingLevel m_LayoutCycleTracingLevel{};
        Xaml::LayoutCycleDebugBreakLevel LayoutCycleDebugBreakLevel() { return m_LayoutCycleDebugBreakLevel; }
        void LayoutCycleDebugBreakLevel(Xaml::LayoutCycleDebugBreakLevel const& value) { m_LayoutCycleDebugBreakLevel = value; }
        Xaml::LayoutCycleDebugBreakLevel m_LayoutCycleDebugBreakLevel{};
    };
}
