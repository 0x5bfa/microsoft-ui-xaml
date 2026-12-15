// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DxamlCoreTestHooks.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Settings/XamlOptionalChanges/XamlOptionalChanges.mux.h"
#include "runtime/lifetime/Diagnostics.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DxamlCoreTestHooks : DxamlCoreTestHooksT<DxamlCoreTestHooks>
    {
        static Xaml::DxamlCoreTestHooks GetForCurrentThread()
        {
            auto manager = Hosting::implementation::WindowsXamlManager::GetForCurrentThread();
            if (!manager) return nullptr;
            auto& hooks = get_self<Hosting::implementation::WindowsXamlManager>(manager)->testHooks;
            if (!hooks) hooks = make<DxamlCoreTestHooks>();
            return hooks;
        }

        static void PerformProcessWideLeakDetection(int32_t threshold)
        {
            winrt::clear_factory_cache();
            mux::runtime::drain_releases();
            mux::runtime::collect_cycles();
            mux::runtime::drain_releases();
            auto count = mux::runtime::tracked_object_count();
            if (count > static_cast<uint32_t>(threshold))
                OutputDebugStringW((L"WinUI tracked objects remaining after collection: " + to_hstring(count) + L"\n").c_str());
        }

        void ResetOptionalChanges() { Settings::implementation::XamlOptionalChanges::reset_for_tests(); }
    };
}
