// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AutoSuggestBoxAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AutoSuggestBoxAutomationPeer : generated::AutoSuggestBoxAutomationPeerT<AutoSuggestBoxAutomationPeer>
    {
        explicit AutoSuggestBoxAutomationPeer(Controls::AutoSuggestBox const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        hstring GetClassNameCore() override { return L"AutoSuggestBox"; }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::Invoke) return get_strong().as<Automation::Provider::IInvokeProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        collections::IVectorView<Peer> GetControlledPeersCore() override;
        void Invoke();
    };
}
