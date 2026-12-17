// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewTabTearOutWindowRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewTabTearOutRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewExternalTornOutTabsDroppingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewExternalTornOutTabsDroppedEventArgs.h"
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Windowing.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Window = UI::Windowing::AppWindow;
        using Region = UI::Input::NonClientRegionKind;
        // XAML objects are thread-affine. Only a tab strip on this dispatcher
        // can synchronously accept a tab during the native move-size loop.
        thread_local std::vector<weak_ref<Controls::TabView>> targets;

        bool contains(TabView::Rect const& rect, TabView::Point const& point, float margin = 0)
        {
            return point.X >= rect.X - margin && point.Y >= rect.Y - margin &&
                point.X < rect.X + rect.Width + margin && point.Y < rect.Y + rect.Height + margin;
        }

        void caption_region(TabView::PointerSource const& source, std::optional<TabView::ScreenRect> previous,
            std::optional<TabView::ScreenRect> next)
        {
            auto regions = source.GetRegionRects(Region::Caption);
            std::vector<TabView::ScreenRect> updated(regions.begin(), regions.end());
            if (previous)
            {
                auto old = std::find(updated.begin(), updated.end(), *previous);
                if (old != updated.end()) updated.erase(old);
            }
            if (next) updated.push_back(*next);
            source.SetRegionRects(Region::Caption, updated);
        }
    }

#define WINUI_XAML_FROM_TABTEAROUT
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabView.cpp"
#undef WINUI_XAML_FROM_TABTEAROUT
}
