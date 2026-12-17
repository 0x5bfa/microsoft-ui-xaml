// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewCellsPanel/TableViewCellsPanel.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRowTemplateSelector/TableViewRowTemplateSelector.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewTemplateColumn/TableViewTemplateColumn.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
#define WINUI_XAML_COLUMNS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.cpp"
#undef WINUI_XAML_COLUMNS

#define WINUI_XAML_COLUMNS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewTemplateColumn/TableViewTemplateColumn.cpp"
#undef WINUI_XAML_COLUMNS

#define WINUI_XAML_COLUMNS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewCellsPanel/TableViewCellsPanel.cpp"
#undef WINUI_XAML_COLUMNS

#define WINUI_XAML_COLUMNS
#include "xaml/Microsoft.UI.Xaml.Controls.Tabular/TableViewRowTemplateSelector/TableViewRowTemplateSelector.cpp"
#undef WINUI_XAML_COLUMNS
}
#endif
