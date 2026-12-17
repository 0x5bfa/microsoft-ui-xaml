// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#ifdef MUX_PRERELEASE
#include "controls/TableView/TableView.h"
#include "controls/TableView/TableViewCellsPanel/TableViewCellsPanel.h"
#include "controls/TableView/TableViewColumn/TableViewColumn.h"
#include "controls/TableView/TableViewRowTemplateSelector/TableViewRowTemplateSelector.h"
#include "controls/TableView/TableViewTemplateColumn/TableViewTemplateColumn.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
#define WINUI_XAML_COLUMNS
#include "controls/TableView/TableViewColumn/TableViewColumn.cpp"
#undef WINUI_XAML_COLUMNS

#define WINUI_XAML_COLUMNS
#include "controls/TableView/TableViewTemplateColumn/TableViewTemplateColumn.cpp"
#undef WINUI_XAML_COLUMNS

#define WINUI_XAML_COLUMNS
#include "controls/TableView/TableViewCellsPanel/TableViewCellsPanel.cpp"
#undef WINUI_XAML_COLUMNS

#define WINUI_XAML_COLUMNS
#include "controls/TableView/TableViewRowTemplateSelector/TableViewRowTemplateSelector.cpp"
#undef WINUI_XAML_COLUMNS
}
#endif
