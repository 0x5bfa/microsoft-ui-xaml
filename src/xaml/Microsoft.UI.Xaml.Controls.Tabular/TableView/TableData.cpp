// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/SelectionChangedEventArgs.h"
#include "xaml/hosting/Host.h"
#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewGroupCollapsedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewGroupExpandingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupInfo/TableViewGroupInfo.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRow/TableViewRow.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewSortedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewSortingEventArgs.h"
#endif

#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_TABLEDATA
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.cpp"
#undef WINUI_XAML_TABLEDATA
}
#endif
