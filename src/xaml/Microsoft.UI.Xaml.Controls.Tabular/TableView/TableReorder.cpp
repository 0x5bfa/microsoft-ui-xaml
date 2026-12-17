// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewColumnReorderedEventArgs.h"
#include "xaml/Microsoft.UI.Private.Controls/TableViewTestHooks/TableViewTestHooks.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    // The frozen region is the contiguous leading prefix, including hidden columns.
    static size_t prefix(std::vector<Tabular::TableViewColumn> const& order)
    {
        size_t count{};
        while (count < order.size() && order[count].FrozenEdge() == TableViewFrozenEdge::Leading) ++count;
        return count;
    }

#define WINUI_XAML_TABLEREORDER
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.cpp"
#undef WINUI_XAML_TABLEREORDER

#define WINUI_XAML_TABLEREORDER
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.cpp"
#undef WINUI_XAML_TABLEREORDER
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    namespace grid = winrt::Microsoft::UI::Xaml::Controls::Tabular;

    static grid::implementation::TableView* table_from(TableViewTestHooks::Object const& object)
    {
        auto table = object.try_as<grid::TableView>();
        return table ? get_self<grid::implementation::TableView>(table) : nullptr;
    }

#define WINUI_XAML_TABLEREORDER
#include "xaml/Microsoft.UI.Private.Controls/TableViewTestHooks/TableViewTestHooks.cpp"
#undef WINUI_XAML_TABLEREORDER
}
#endif
