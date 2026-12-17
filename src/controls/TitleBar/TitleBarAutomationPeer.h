// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TitleBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TitleBarAutomationPeer : generated::TitleBarAutomationPeerT<TitleBarAutomationPeer>
    {
        explicit TitleBarAutomationPeer(Controls::TitleBar const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetNameCore() override;
    };
}
