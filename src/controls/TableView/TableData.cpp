// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Control/Control.h"
#include "controls/Selector/SelectionChangedEventArgs.h"
#include "xaml/hosting/Host.h"
#ifdef MUX_PRERELEASE
#include "controls/TableView/TableView.h"
#include "controls/TableView/TableViewColumn/TableViewColumn.h"
#include "controls/TableView/TableViewGroupCollapsedEventArgs.h"
#include "controls/TableView/TableViewGroupExpandingEventArgs.h"
#include "controls/TableView/TableViewGroupInfo/TableViewGroupInfo.h"
#include "controls/TableView/TableViewRow/TableViewRow.h"
#include "controls/TableView/TableViewSortedEventArgs.h"
#include "controls/TableView/TableViewSortingEventArgs.h"
#endif

#ifdef MUX_PRERELEASE
#include "controls/ItemsControl/ItemValues.h"
#include "framework/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_TABLEDATA
#include "controls/TableView/TableView.cpp"
#undef WINUI_XAML_TABLEDATA
}
#endif
