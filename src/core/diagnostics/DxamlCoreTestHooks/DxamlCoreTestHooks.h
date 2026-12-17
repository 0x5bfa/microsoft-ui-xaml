// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DxamlCoreTestHooks.g.h"
#include "framework/WindowsXamlManager/WindowsXamlManager.h"
#include "framework/XamlOptionalChanges/XamlOptionalChanges.h"
#include "core/lifetime/Diagnostics.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DxamlCoreTestHooks : DxamlCoreTestHooksT<DxamlCoreTestHooks>
    {
        static Xaml::DxamlCoreTestHooks GetForCurrentThread();

        static void PerformProcessWideLeakDetection(int32_t threshold);

        void ResetOptionalChanges();
    };
}
