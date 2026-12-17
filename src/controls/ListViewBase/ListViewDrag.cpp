// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "media/animation/Transition/Transition.h"
#include "controls/ListViewBase/ListViewBase.h"
#include "controls/ListView/ListViewItem.h"
#include "controls/GridView/GridViewItem.h"
#include "controls/ListViewBase/DragItemsStartingEventArgs.h"
#include "controls/ListViewBase/DragItemsCompletedEventArgs.h"
#include "controls/ItemCollection/ItemCollection.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_LISTVIEWDRAG
#include "controls/ListView/ListViewItem.cpp"
#undef WINUI_XAML_FROM_LISTVIEWDRAG

#define WINUI_XAML_LISTVIEWDRAG
#include "controls/GridView/GridViewItem.cpp"
#undef WINUI_XAML_LISTVIEWDRAG

#define WINUI_XAML_FROM_LISTVIEWDRAG
#include "controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWDRAG
}
