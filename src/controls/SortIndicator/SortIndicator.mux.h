// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.SortIndicator.mux.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct SortIndicator : generated::SortIndicatorT<SortIndicator>
    {
        Visual default_content() override;
        void replaced(Property const&, Object const&, Object const&) override;
        Peer OnCreateAutomationPeer() override;
    };
}
