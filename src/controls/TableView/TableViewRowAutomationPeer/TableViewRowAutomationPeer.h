// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewRowAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewRowAutomationPeer : generated::TableViewRowAutomationPeerT<TableViewRowAutomationPeer>
    {
        explicit TableViewRowAutomationPeer(Tabular::TableViewRow const& value);
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& kind) override;
        void Select();
        void AddToSelection();
        void RemoveFromSelection();
        bool IsSelected();
        Provider SelectionContainer();
        hstring GetNameCore() override;
        winrt::Windows::Foundation::Collections::IVector<Peer> GetChildrenCore() override;
    };
}
