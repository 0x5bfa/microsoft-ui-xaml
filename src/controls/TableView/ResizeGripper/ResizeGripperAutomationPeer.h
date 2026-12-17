// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ResizeGripperAutomationPeer.mux.g.h"
#include "framework/ResourceLoader/strings/TabularStrings.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ResizeGripperAutomationPeer : generated::ResizeGripperAutomationPeerT<ResizeGripperAutomationPeer>
    {
        explicit ResizeGripperAutomationPeer(Controls::ResizeGripper const& element);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetNameCore() override;
    };
}
