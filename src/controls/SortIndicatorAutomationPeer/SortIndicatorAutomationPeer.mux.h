// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.SortIndicatorAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct SortIndicatorAutomationPeer : generated::SortIndicatorAutomationPeerT<SortIndicatorAutomationPeer>
    {
        explicit SortIndicatorAutomationPeer(Controls::SortIndicator const& element) { owner = element; }
        Type GetAutomationControlTypeCore() override { return Type::Image; }
        hstring GetClassNameCore() override { return L"SortIndicator"; }
    };
}
