// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.AccessKeyManager.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct AccessKeyManager : AccessKeyManagerT<AccessKeyManager>
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<IInspectable, IInspectable>;
        static bool IsDisplayModeEnabled();
        static bool AreKeyTipsEnabled();
        static void AreKeyTipsEnabled(bool value);
        static event_token IsDisplayModeEnabledChanged(Handler const&);
        static void IsDisplayModeEnabledChanged(event_token const&) noexcept;
        static void ExitDisplayMode();
        static void EnterDisplayMode(Xaml::XamlRoot const&);
    };
}
