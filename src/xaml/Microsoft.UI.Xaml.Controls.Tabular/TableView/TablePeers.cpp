// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"
#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewAutomationPeer/TableViewAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewCellAutomationPeer/TableViewCellAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeaderAutomationPeer/TableViewColumnHeaderAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeader/TableViewGroupHeader.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeaderAutomationPeer/TableViewGroupHeaderAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRow/TableViewRow.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRowAutomationPeer/TableViewRowAutomationPeer.h"
#endif

#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml/Resources/TabularStrings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    using FEPeer = Automation::Peers::FrameworkElementAutomationPeer;
    using Raw = Automation::Provider::IRawElementProviderSimple;
    using Peers = winrt::Windows::Foundation::Collections::IVector<Automation::Peers::AutomationPeer>;
    using Element = Xaml::implementation::UIElement;

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeader/TableViewGroupHeader.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRow/TableViewRow.cpp"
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
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewAutomationPeer/TableViewAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRowAutomationPeer/TableViewRowAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewCellAutomationPeer/TableViewCellAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeaderAutomationPeer/TableViewGroupHeaderAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS

#define WINUI_XAML_TABLEPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeaderAutomationPeer/TableViewColumnHeaderAutomationPeer.cpp"
#undef WINUI_XAML_TABLEPEERS
}
#endif
