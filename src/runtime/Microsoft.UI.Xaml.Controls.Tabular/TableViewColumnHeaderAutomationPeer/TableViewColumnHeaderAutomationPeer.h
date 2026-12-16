// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewColumnHeaderAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewColumnHeaderAutomationPeer : generated::TableViewColumnHeaderAutomationPeerT<TableViewColumnHeaderAutomationPeer>
    {
        explicit TableViewColumnHeaderAutomationPeer(Tabular::TableViewColumnHeader const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::HeaderItem; }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::Invoke) return get_strong().as<Automation::Provider::IInvokeProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        void Invoke();
        hstring GetHelpTextCore() override;
        hstring GetNameCore() override;
    };
}
