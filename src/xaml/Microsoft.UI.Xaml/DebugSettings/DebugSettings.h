// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DebugSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DebugSettings : generated::DebugSettingsT<DebugSettings>
    {
        bool EnableFrameRateCounter();
        void EnableFrameRateCounter(bool value);
        bool m_EnableFrameRateCounter{};
        bool IsBindingTracingEnabled();
        void IsBindingTracingEnabled(bool value);
        bool m_IsBindingTracingEnabled{ true };
        static void binding_failed(hstring const& path, std::wstring_view member);
        static void resource_failed(hstring const& message);
        bool IsTextPerformanceVisualizationEnabled();
        void IsTextPerformanceVisualizationEnabled(bool value);
        bool m_IsTextPerformanceVisualizationEnabled{};
        bool FailFastOnErrors();
        void FailFastOnErrors(bool value);
        bool m_FailFastOnErrors{};
        bool IsXamlResourceReferenceTracingEnabled();
        void IsXamlResourceReferenceTracingEnabled(bool value);
        bool m_IsXamlResourceReferenceTracingEnabled{};
        Xaml::LayoutCycleTracingLevel LayoutCycleTracingLevel();
        void LayoutCycleTracingLevel(Xaml::LayoutCycleTracingLevel const& value);
        Xaml::LayoutCycleTracingLevel m_LayoutCycleTracingLevel{};
        Xaml::LayoutCycleDebugBreakLevel LayoutCycleDebugBreakLevel();
        void LayoutCycleDebugBreakLevel(Xaml::LayoutCycleDebugBreakLevel const& value);
        Xaml::LayoutCycleDebugBreakLevel m_LayoutCycleDebugBreakLevel{};
    };
}
