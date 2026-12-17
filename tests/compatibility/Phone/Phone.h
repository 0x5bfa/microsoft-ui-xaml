// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "../DeploymentContext.h"
#include <exception>

namespace test
{
    struct PhoneActivationApp : winrt::Microsoft::UI::Xaml::ApplicationT<PhoneActivationApp> {};

    inline void probe_phone_factories(DeploymentContext const& deployment, int count, wchar_t** classes)
    {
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
    }

    inline int verify_phone(int count, wchar_t** classes)
    {
        using winrt::Microsoft::UI::Dispatching::DispatcherQueue;
        using winrt::Microsoft::UI::Xaml::Application;
        DeploymentContext deployment(true);
        winrt::init_apartment(winrt::apartment_type::single_threaded);
        std::exception_ptr failure;
        Application::Start([&](auto const&)
        {
            winrt::make<PhoneActivationApp>();
            // Legacy Phone factories resolve brush defaults through Application::Current().
            auto queue = DispatcherQueue::GetForCurrentThread();
            winrt::check_bool(queue.TryEnqueue([&]
            {
                try { probe_phone_factories(deployment, count, classes); }
                catch (...) { failure = std::current_exception(); }
                Application::Current().Exit();
            }));
        });
        winrt::clear_factory_cache();
        winrt::uninit_apartment();
        if (failure) std::rethrow_exception(failure);
        return 0;
    }
}
