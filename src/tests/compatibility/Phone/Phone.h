// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "../DeploymentContext.h"

namespace test
{
    inline int verify_phone(int count, wchar_t** classes)
    {
        DeploymentContext deployment(true);
        winrt::init_apartment(winrt::apartment_type::single_threaded);
        for (int index = 0; index < count; ++index)
        {
            auto name = classes[index];
            deployment.verify_registration(name);
            winrt::hstring id{ name };
            winrt::com_ptr<::IActivationFactory> factory;
            winrt::check_hresult(RoGetActivationFactory(static_cast<HSTRING>(winrt::get_abi(id)),
                __uuidof(::IActivationFactory), factory.put_void()));
            winrt::check_pointer(factory.get());
            std::printf("factory %ls\n", name);
        }
        auto module = GetModuleHandleW(L"Microsoft.UI.Xaml.Phone.dll");
        if (!module) module = winrt::check_pointer(GetModuleHandleW(L"Microsoft.UI.Xaml.dll"));
        wchar_t path[32768]{};
        auto length = GetModuleFileNameW(module, path, ARRAYSIZE(path));
        winrt::check_bool(length && length < ARRAYSIZE(path));
        std::printf("server %s\n", winrt::to_string(path).c_str());
        winrt::uninit_apartment();
        return 0;
    }
}
