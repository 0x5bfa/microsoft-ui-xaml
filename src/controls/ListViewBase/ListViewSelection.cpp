// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "media/audio/ElementSoundPlayer/ElementSoundPlayer.h"
#include "controls/ListViewBase/ListViewBase.h"
#include "controls/ListViewBase/ItemClickEventArgs.h"
#include "controls/ListView/ListViewItem.h"
#include "controls/GridView/GridViewItem.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;

#define WINUI_XAML_FROM_LISTVIEWSELECTION_1
#include "controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWSELECTION_1

    // Handle navigation before the scrolling host sees a key bubbled from an item.
#define WINUI_XAML_FROM_LISTVIEWSELECTION
#include "controls/ListView/ListViewItem.cpp"
#undef WINUI_XAML_FROM_LISTVIEWSELECTION

#define WINUI_XAML_LISTVIEWSELECTION
#include "controls/GridView/GridViewItem.cpp"
#undef WINUI_XAML_LISTVIEWSELECTION

#define WINUI_XAML_FROM_LISTVIEWSELECTION_2
#include "controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWSELECTION_2
}
