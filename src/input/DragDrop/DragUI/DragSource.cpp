// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "input/DragDrop/DragUI/DragConnection.h"
#include "input/DragDrop/DragUI/DragUI.h"
#include "input/DragDrop/DragStartingEventArgs/DragStartingEventArgs.h"
#include "input/DragDrop/DropCompletedEventArgs/DropCompletedEventArgs.h"
#include "framework/UIElement/UIElement.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace drag = mux::runtime::drag;
    using Operation = drag::Result;

#define WINUI_XAML_FROM_DRAGSOURCE
#include "framework/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_DRAGSOURCE
}

namespace mux::runtime::drag
{
    void automatic(Visual target, input::PointerPoint const& point)
    {
        for (auto const& item : route(target))
        {
            if (!item.CanDrag()) continue;
            if (!item.XamlRoot() || !item.XamlRoot().ContentIsland()) return;
            auto result = item.StartDragAsync(point);
            result.Completed([](auto&&, auto&&) {});
            return;
        }
    }
}
