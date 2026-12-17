// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#ifdef MUX_PRERELEASE
#include "xaml/Microsoft.UI.Private.Controls/ResizeGripper/ResizeGripper.h"
#include "xaml/Microsoft.UI.Private.Controls/ResizeGripper/ResizeGripperDragCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Private.Controls/ResizeGripper/ResizeGripperDragDeltaEventArgs.h"
#include "xaml/Microsoft.UI.Private.Controls/SortIndicator/SortIndicator.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    template<class Args>
    using DragHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::ResizeGripper, Args>;

#define WINUI_XAML_COLUMNCONTROLS
#include "xaml/Microsoft.UI.Private.Controls/ResizeGripper/ResizeGripper.cpp"
#undef WINUI_XAML_COLUMNCONTROLS

#define WINUI_XAML_COLUMNCONTROLS
#include "xaml/Microsoft.UI.Private.Controls/SortIndicator/SortIndicator.cpp"
#undef WINUI_XAML_COLUMNCONTROLS
}
#endif
