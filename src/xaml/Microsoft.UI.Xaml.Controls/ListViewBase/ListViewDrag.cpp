// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListView/ListViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/GridView/GridViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/DragItemsStartingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/DragItemsCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_LISTVIEWDRAG
#include "xaml/Microsoft.UI.Xaml.Controls/ListView/ListViewItem.cpp"
#undef WINUI_XAML_FROM_LISTVIEWDRAG

#define WINUI_XAML_LISTVIEWDRAG
#include "xaml/Microsoft.UI.Xaml.Controls/GridView/GridViewItem.cpp"
#undef WINUI_XAML_LISTVIEWDRAG

#define WINUI_XAML_FROM_LISTVIEWDRAG
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWDRAG
}
