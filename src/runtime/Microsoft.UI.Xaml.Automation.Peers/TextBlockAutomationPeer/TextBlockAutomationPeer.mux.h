// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TextBlockAutomationPeer.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TextBlockAutomationPeer/TextDocumentPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TextBlockAutomationPeer : TextDocumentPeer<generated::TextBlockAutomationPeerT<TextBlockAutomationPeer>>
    {
        explicit TextBlockAutomationPeer(Controls::TextBlock const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Text; }
        hstring GetNameCore() override;
    };
}
