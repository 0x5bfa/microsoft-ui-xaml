// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.h"
#include "xaml/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

    namespace
    {
        using Mode = PopupPlacementMode;
        struct Placement
        {
            Mode mode;
            bool vertical;
            bool after;
            int align; // -1 near edge, 0 centered, 1 far edge
        };

        constexpr Placement placements[]{
            { Mode::Top, true, false, 0 }, { Mode::Bottom, true, true, 0 },
            { Mode::Left, false, false, 0 }, { Mode::Right, false, true, 0 },
            { Mode::TopEdgeAlignedLeft, true, false, -1 }, { Mode::TopEdgeAlignedRight, true, false, 1 },
            { Mode::BottomEdgeAlignedLeft, true, true, -1 }, { Mode::BottomEdgeAlignedRight, true, true, 1 },
            { Mode::LeftEdgeAlignedTop, false, false, -1 }, { Mode::LeftEdgeAlignedBottom, false, false, 1 },
            { Mode::RightEdgeAlignedTop, false, true, -1 }, { Mode::RightEdgeAlignedBottom, false, true, 1 }
        };

        float aligned(float origin, float extent, float length, int align)
        {
            return origin + (extent - length) * (align + 1) * .5f;
        }

        float overflow(float start, float length, float limit)
        {
            return std::max(0.f, -start) + std::max(0.f, start + length - limit);
        }

        Rect placement_area(Popup& popup, Size size)
        {
            if (popup.IsConstrainedToRootBounds() || popup.modal()) return { 0, 0, size.Width, size.Height };
            auto root = popup.XamlRoot();
            auto target = popup.PlacementTarget();
            Point point{};
            if (target && target.XamlRoot() == root && popup.DesiredPlacement() != Mode::Auto)
            {
                auto anchor = popup.node(target).absolute();
                point = { anchor.X + anchor.Width / 2, anchor.Y + anchor.Height / 2 };
            }
            else
            {
                auto origin = popup.world_transform().TransformPoint({ 0, 0 });
                float sign = popup.FlowDirection() == Xaml::FlowDirection::RightToLeft ? -1.f : 1.f;
                point = { origin.x + sign * float(popup.HorizontalOffset()), origin.y + float(popup.VerticalOffset()) };
            }
            return get_self<Xaml::implementation::XamlRoot>(root)->popup_area(point);
        }
    }

#define WINUI_XAML_FROM_POPUPLAYOUT
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.cpp"
#undef WINUI_XAML_FROM_POPUPLAYOUT
}
