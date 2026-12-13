// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewRowAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewRowAutomationPeer : generated::TableViewRowAutomationPeerT<TableViewRowAutomationPeer>
    {
        explicit TableViewRowAutomationPeer(Tabular::TableViewRow const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::DataItem; }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::SelectionItem) return get_strong().as<Automation::Provider::ISelectionItemProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        void Select();
        void AddToSelection();
        void RemoveFromSelection();
        bool IsSelected();
        Provider SelectionContainer();
        hstring GetNameCore() override;
        winrt::Windows::Foundation::Collections::IVector<Peer> GetChildrenCore() override;
    };
}
