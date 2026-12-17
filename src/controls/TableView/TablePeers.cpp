// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "automation/peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "framework/UIElement/UIElement.h"
#include "core/hosting/Host.h"
#ifdef MUX_PRERELEASE
#include "controls/TableView/TableView.h"
#include "controls/TableView/TableViewAutomationPeer/TableViewAutomationPeer.h"
#include "controls/TableView/TableViewCellAutomationPeer/TableViewCellAutomationPeer.h"
#include "controls/TableView/TableViewColumnHeader/TableViewColumnHeader.h"
#include "controls/TableView/TableViewColumnHeaderAutomationPeer/TableViewColumnHeaderAutomationPeer.h"
#include "controls/TableView/TableViewGroupHeader/TableViewGroupHeader.h"
#include "controls/TableView/TableViewGroupHeaderAutomationPeer/TableViewGroupHeaderAutomationPeer.h"
#include "controls/TableView/TableViewRow/TableViewRow.h"
#include "controls/TableView/TableViewRowAutomationPeer/TableViewRowAutomationPeer.h"
#endif

#ifdef MUX_PRERELEASE
#include "controls/ItemsControl/ItemValues.h"
#include "framework/ResourceLoader/strings/TabularStrings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    using FEPeer = Automation::Peers::FrameworkElementAutomationPeer;
    using Raw = Automation::Provider::IRawElementProviderSimple;
    using Peers = winrt::Windows::Foundation::Collections::IVector<Automation::Peers::AutomationPeer>;
    using Element = Xaml::implementation::UIElement;

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableView.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewColumnHeader/TableViewColumnHeader.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewGroupHeader/TableViewGroupHeader.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewRow/TableViewRow.cpp"
#undef WINUI_XAML_TABLEPEERS

    template<typename T>
    static T ancestor(Xaml::UIElement element)
    {
        for (; element; element = Element::node(element).visual_parent())
            if (auto match = element.try_as<T>()) return match;
        throw hresult_error(RO_E_CLOSED);
    }

    static Tabular::TableView table_of(Xaml::UIElement const& element)
    {
        return ancestor<Tabular::TableView>(element);
    }

    static Tabular::TableViewRow row_of(Xaml::UIElement const& element)
    {
        return ancestor<Tabular::TableViewRow>(element);
    }

    static auto cells_of(Tabular::TableViewRow const& row)
    {
        auto panel = get_self<TableViewRow>(row)->cells.get();
        if (!panel) throw hresult_error(RO_E_CLOSED);
        return panel.Children();
    }

    static auto host_of(Tabular::TableView const& table)
    {
        table.ApplyTemplate();
        auto host = get_self<TableView>(table)->repeater.get();
        if (!host) throw hresult_error(RO_E_CLOSED);
        return host;
    }

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewAutomationPeer/TableViewAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewRowAutomationPeer/TableViewRowAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewCellAutomationPeer/TableViewCellAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewGroupHeaderAutomationPeer/TableViewGroupHeaderAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "controls/TableView/TableViewColumnHeaderAutomationPeer/TableViewColumnHeaderAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS
}
#endif
