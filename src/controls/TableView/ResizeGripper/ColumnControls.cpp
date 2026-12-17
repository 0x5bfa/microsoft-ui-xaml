// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Control/Control.h"
#ifdef MUX_PRERELEASE
#include "controls/TableView/ResizeGripper/ResizeGripper.h"
#include "controls/TableView/ResizeGripper/ResizeGripperDragCompletedEventArgs.h"
#include "controls/TableView/ResizeGripper/ResizeGripperDragDeltaEventArgs.h"
#include "controls/TableView/SortIndicator/SortIndicator.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    template<class Args>
    using DragHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::ResizeGripper, Args>;

#define WINUI_XAML_COLUMNCONTROLS
#include "controls/TableView/ResizeGripper/ResizeGripper.cpp"
#undef WINUI_XAML_COLUMNCONTROLS

#define WINUI_XAML_COLUMNCONTROLS
#include "controls/TableView/SortIndicator/SortIndicator.cpp"
#undef WINUI_XAML_COLUMNCONTROLS
}
#endif
