// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PasswordBox/PasswordBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/ContextMenuEventArgs.h"
#include "xaml/hosting/Host.h"

#pragma comment(lib, "advapi32.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;

    namespace
    {
        bool reveal_allowed()
        {
            static const bool allowed = []
            {
                constexpr auto path = L"SOFTWARE\\Policies\\Microsoft\\Windows\\CredUI";
                HKEY key{};
                if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) != ERROR_SUCCESS &&
                    RegOpenKeyExW(HKEY_CURRENT_USER, path, 0, KEY_READ, &key) != ERROR_SUCCESS) return true;
                DWORD disabled{}, size = sizeof(disabled);
                auto result = RegGetValueW(key, nullptr, L"DisablePasswordReveal", RRF_RT_REG_DWORD, nullptr, &disabled, &size);
                RegCloseKey(key);
                return result != ERROR_SUCCESS || !disabled;
            }();
            return allowed;
        }
    }

#define WINUI_XAML_FROM_PASSWORDBOXTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/PasswordBox/PasswordBox.cpp"
#undef WINUI_XAML_FROM_PASSWORDBOXTEMPLATE
}
