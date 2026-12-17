// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Control/Control.h"
#include "framework/DataTemplate/DataTemplate.h"
#include "xaml/hosting/Host.h"
#ifdef MUX_PRERELEASE
#include "controls/TableView/TableView.h"
#include "controls/TableView/TableViewColumn/TableViewColumn.h"
#include "controls/TableView/TableViewColumnHeader/TableViewColumnHeader.h"
#include "controls/TableView/TableViewGroupHeader/TableViewGroupHeader.h"
#include "controls/TableView/TableViewRow/TableViewRow.h"
#include "controls/TableView/TableViewTestHooks/TableViewTestHooks.h"
#endif

#ifdef MUX_PRERELEASE
#include "controls/ItemsControl/ItemValues.h"
#include "framework/ResourceLoader/strings/TabularStrings.h"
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
#include "controls/TableView/TableView.cpp"
#undef WINUI_XAML_TABLEVISUALS
}
#endif
