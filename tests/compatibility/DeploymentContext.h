// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

#pragma once

#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>

namespace test
{
    // The same client built against the archived SDK runs in every phase.
    // Push the app-local registrations before initializing the apartment and
    // keep them active through shutdown. Never load a server explicitly here.
    class DeploymentContext
    {
        HANDLE context{};
        ULONG_PTR cookie{};

    public:
        explicit DeploymentContext(bool enabled)
        {
            if (!enabled) return;
            wchar_t manifest[32768]{};
            auto count = GetFullPathNameW(L"Deployment.manifest", ARRAYSIZE(manifest), manifest, nullptr);
            winrt::check_bool(count && count < ARRAYSIZE(manifest));
            ACTCTXW spec{ sizeof(spec) };
            spec.lpSource = manifest;
            context = CreateActCtxW(&spec);
            if (context == INVALID_HANDLE_VALUE) winrt::throw_last_error();
            if (!ActivateActCtx(context, &cookie))
            {
                auto error = GetLastError();
                ReleaseActCtx(context);
                winrt::throw_hresult(HRESULT_FROM_WIN32(error));
            }
        }

        DeploymentContext(DeploymentContext const&) = delete;
        DeploymentContext& operator=(DeploymentContext const&) = delete;
        ~DeploymentContext()
        {
            if (!context) return;
            DeactivateActCtx(0, cookie);
            ReleaseActCtx(context);
        }

        void verify_registration(wchar_t const* name) const
        {
            ACTCTX_SECTION_KEYED_DATA data{ sizeof(data) };
            winrt::check_bool(FindActCtxSectionStringW(FIND_ACTCTX_SECTION_KEY_RETURN_HACTCTX, nullptr,
                ACTIVATION_CONTEXT_SECTION_WINRT_ACTIVATABLE_CLASSES, name, &data));
            bool local = data.hActCtx == context;
            ReleaseActCtx(data.hActCtx);
            if (!local) throw winrt::hresult_error(E_FAIL, L"Activation used the embedded client manifest");
        }

        void verify() const
        {
            if (!context) return;
            // An executable can also contain its original M0 manifest. Verify
            // that both a core class and a former Controls class resolve here.
            for (auto name : { L"Microsoft.UI.Xaml.Controls.Button", L"Microsoft.UI.Xaml.Controls.NavigationView" })
                verify_registration(name);
            winrt::Microsoft::Windows::ApplicationModel::Resources::ResourceManager manager;
            auto language = manager.CreateResourceContext();
            language.QualifierValues().Insert(L"Language", L"en-US");
            auto strings = manager.MainResourceMap().GetSubtree(L"Microsoft.UI.Xaml/Resources");
            auto value = strings.GetValue(L"InfoBarIconSeveritySuccessName", language).ValueAsString();
            std::printf("deployment string %s\n", winrt::to_string(value).c_str());

            for (auto name : { L"Microsoft.UI.Xaml.dll", L"Microsoft.UI.Xaml.Controls.dll", L"Microsoft.UI.Xaml.Controls.Charts.dll",
                L"Microsoft.UI.Xaml.Phone.dll", L"Microsoft.UI.Xaml.Controls.Tabular.dll", L"WinUI.Candidate.dll" })
            {
                if (auto module = GetModuleHandleW(name))
                {
                    wchar_t path[32768]{};
                    auto count = GetModuleFileNameW(module, path, ARRAYSIZE(path));
                    winrt::check_bool(count && count < ARRAYSIZE(path));
                    std::printf("deployment module %s\n", winrt::to_string(path).c_str());
                }
            }
        }
    };
}
