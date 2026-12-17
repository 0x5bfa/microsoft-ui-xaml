// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    Raw TableViewRowAutomationPeer::SelectionContainer()
    {
        return ProviderFromPeer(FEPeer::CreatePeerForElement(table_of(Owner())));
    }

    bool TableViewRowAutomationPeer::IsSelected()
    {
        return row_of(Owner()).IsSelected();
    }

    void TableViewRowAutomationPeer::Select()
    {
        auto item = row_of(Owner());
        table_of(item).Select(get_self<TableViewRow>(item)->index);
    }

    void TableViewRowAutomationPeer::AddToSelection()
    {
        if (!IsSelected() && table_of(Owner()).SelectedIndex() >= 0) throw hresult_illegal_method_call();
        Select();
    }

    void TableViewRowAutomationPeer::RemoveFromSelection()
    {
        auto item = row_of(Owner());
        table_of(item).Deselect(get_self<TableViewRow>(item)->index);
    }

    Peers TableViewRowAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        for (auto const& cell : cells_of(row_of(Owner()))) result.Append(FEPeer::CreatePeerForElement(cell));
        return result;
    }

    hstring TableViewRowAutomationPeer::GetNameCore()
    {
        auto separator = mux::runtime::tabular_string(L"TableViewCellTextSeparator", L", ");
        std::wstring label;
        for (auto const& child : GetChildrenCore())
        {
            auto name = child.GetName();
            if (name.empty()) continue;
            if (!label.empty()) label += separator.c_str();
            label += name;
        }
        return label.empty() ? FrameworkElementAutomationPeer::GetNameCore() : hstring(label);
    }
#else
#include "Controls.Tabular.TableViewRowAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewRowAutomationPeer::TableViewRowAutomationPeer(Tabular::TableViewRow const& value) { owner = value; }

    Type TableViewRowAutomationPeer::GetAutomationControlTypeCore() { return Type::DataItem; }

    Object TableViewRowAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::SelectionItem) return get_strong().as<Automation::Provider::ISelectionItemProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
}
#endif
