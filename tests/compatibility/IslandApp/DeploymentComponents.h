// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "../DeploymentContext.h"

namespace test
{
    // These unpackaged clients use loose XBFs. Read the component's own PRI
    // with MRT Core, just as the app build would consume the component index.
    // Only the parent writes files and it chooses the two destination paths.
    inline void component_themes(std::wstring const& component)
    {
        namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;
        wchar_t path[32768]{};
        auto count = GetFullPathNameW((component + L".pri").c_str(), ARRAYSIZE(path), path, nullptr);
        winrt::check_bool(count && count < ARRAYSIZE(path));
        mrt::ResourceManager manager{ winrt::hstring(path) };
        auto themes = manager.MainResourceMap().GetSubtree(L"Files/" + component + L"/Themes");
        for (auto name : { L"themeresources.xbf", L"generic.xbf" })
        {
            auto value = themes.GetValue(name);
            if (value.Kind() != mrt::ResourceCandidateKind::EmbeddedData) throw winrt::hresult_error(E_FAIL);
            auto bytes = value.ValueAsBytes();
            if (bytes.empty()) throw winrt::hresult_error(E_FAIL);
            constexpr char hex[] = "0123456789ABCDEF";
            std::string encoded;
            encoded.reserve(bytes.size() * 2);
            for (uint8_t byte : bytes)
            {
                encoded += hex[byte >> 4];
                encoded += hex[byte & 15];
            }
            std::printf("xbf %ls %s\n", name, encoded.c_str());
        }
    }

    inline void component_factories(DeploymentContext const& deployment, wchar_t const* server,
        int count, wchar_t** classes)
    {
        using GetFactory = HRESULT(__stdcall*)(HSTRING, ::IActivationFactory**);
        auto get = [](wchar_t const* dll)
        {
            auto module = winrt::check_pointer(GetModuleHandleW(dll));
            return reinterpret_cast<GetFactory>(winrt::check_pointer(GetProcAddress(module, "DllGetActivationFactory")));
        };
        // Only WinRT loads the servers. Check the exported entry points too:
        // a missing Final registration must not hide a factory in the core.
        auto appFactory = winrt::get_activation_factory<winrt::Microsoft::UI::Xaml::Application>();
        constexpr auto core = L"Microsoft.UI.Xaml.dll";
        auto coreFactory = get(core);
        bool absent = std::wstring_view(server) == L"absent";
        bool integrated = std::wstring_view(server) == core;
        for (int i = 0; i < count; ++i)
        {
            auto name = classes[i];
            if (!absent) deployment.verify_registration(name);
            winrt::hstring id{ name };
            auto raw = static_cast<HSTRING>(winrt::get_abi(id));
            winrt::com_ptr<::IActivationFactory> activated, direct;
            auto hr = RoGetActivationFactory(raw, __uuidof(::IActivationFactory), activated.put_void());
            auto local = coreFactory(raw, direct.put());
            std::printf("factory %ls %08X %08X\n", name, unsigned(hr), unsigned(local));
            if (integrated)
            {
                winrt::check_hresult(local);
                winrt::check_pointer(direct.get());
            }
            else if (local != CLASS_E_CLASSNOTAVAILABLE || direct)
                throw winrt::hresult_error(E_FAIL, L"Unexpected component factory in XAML core");
            if (absent)
            {
                if (hr != REGDB_E_CLASSNOTREG || activated)
                    throw winrt::hresult_error(E_FAIL, L"Tabular must not activate in Final");
            }
            else
            {
                winrt::check_hresult(hr);
                winrt::check_pointer(activated.get());
                if (!integrated)
                {
                    winrt::check_hresult(get(server)(raw, direct.put()));
                    winrt::check_pointer(direct.get());
                }
            }
        }
    }
}
