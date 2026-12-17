// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml/DataTemplate/DataTemplate.h"
#include "xaml/hosting/Host.h"
#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeader/TableViewGroupHeader.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRow/TableViewRow.h"
#include "xaml/Microsoft.UI.Private.Controls/TableViewTestHooks/TableViewTestHooks.h"
#endif

#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml/Resources/TabularStrings.h"
#include <winrt/Microsoft.UI.Private.Controls.h>

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    namespace priv = winrt::Microsoft::UI::Private::Controls;

    struct RowFactory : winrt::implements<RowFactory, Xaml::IElementFactory>
    {
        explicit RowFactory(weak_ref<TableView> table) : owner(table) {}
        Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args)
        {
            if (auto table = owner.get()) return table->make_row(args.Data());
            throw hresult_error(RO_E_CLOSED);
        }
        void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args)
        {
            Xaml::implementation::DataTemplate::recycle(args);
        }
        weak_ref<TableView> owner;
    };

#define WINUI_XAML_TABLEVISUALS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.cpp"
#undef WINUI_XAML_TABLEVISUALS
}
#endif
