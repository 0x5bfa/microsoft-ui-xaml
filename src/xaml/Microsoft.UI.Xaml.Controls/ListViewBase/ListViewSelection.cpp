// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ItemClickEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListView/ListViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/GridView/GridViewItem.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;

#define WINUI_XAML_FROM_LISTVIEWSELECTION_1
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWSELECTION_1

    // Handle navigation before the scrolling host sees a key bubbled from an item.
#define WINUI_XAML_FROM_LISTVIEWSELECTION
#include "xaml/Microsoft.UI.Xaml.Controls/ListView/ListViewItem.cpp"
#undef WINUI_XAML_FROM_LISTVIEWSELECTION

#define WINUI_XAML_LISTVIEWSELECTION
#include "xaml/Microsoft.UI.Xaml.Controls/GridView/GridViewItem.cpp"
#undef WINUI_XAML_LISTVIEWSELECTION

#define WINUI_XAML_FROM_LISTVIEWSELECTION_2
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWSELECTION_2
}
