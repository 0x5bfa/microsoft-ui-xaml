// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TeachingTipPlacementMode TeachingTip::GetFlowDirectionAdjustedPlacement(const TeachingTipPlacementMode& placementMode)
    {
        if (FlowDirection() == Xaml::FlowDirection::LeftToRight)
        {
            return placementMode;
        }
        else
        {
            switch (placementMode)
            {
                case TeachingTipPlacementMode::Auto:
                    return TeachingTipPlacementMode::Auto;
                case TeachingTipPlacementMode::Left:
                    return TeachingTipPlacementMode::Right;
                case TeachingTipPlacementMode::Right:
                    return TeachingTipPlacementMode::Left;
                case TeachingTipPlacementMode::Top:
                    return TeachingTipPlacementMode::Top;
                case TeachingTipPlacementMode::Bottom:
                    return TeachingTipPlacementMode::Bottom;
                case TeachingTipPlacementMode::LeftBottom:
                    return TeachingTipPlacementMode::RightBottom;
                case TeachingTipPlacementMode::LeftTop:
                    return TeachingTipPlacementMode::RightTop;
                case TeachingTipPlacementMode::TopLeft:
                    return TeachingTipPlacementMode::TopRight;
                case TeachingTipPlacementMode::TopRight:
                    return TeachingTipPlacementMode::TopLeft;
                case TeachingTipPlacementMode::RightTop:
                    return TeachingTipPlacementMode::LeftTop;
                case TeachingTipPlacementMode::RightBottom:
                    return TeachingTipPlacementMode::LeftBottom;
                case TeachingTipPlacementMode::BottomRight:
                    return TeachingTipPlacementMode::BottomLeft;
                case TeachingTipPlacementMode::BottomLeft:
                    return TeachingTipPlacementMode::BottomRight;
                case TeachingTipPlacementMode::Center:
                    return TeachingTipPlacementMode::Center;
            }
        }
        return TeachingTipPlacementMode::Auto;
    }

    std::tuple<TeachingTipPlacementMode, bool> TeachingTip::DetermineEffectivePlacement()
    {
        // An unconstrained tip follows the requested placement across monitor boundaries.
        if (!ShouldConstrainToRootBounds() && m_returnTop)
        {
            auto const placement =  GetFlowDirectionAdjustedPlacement(PreferredPlacement());
            if (placement == Mode::Auto)
            {
                return std::make_tuple(Mode::Top, false);
            }
            return std::make_tuple(placement, false);
        }

        if (IsOpen() && m_placement != Mode::Auto)
        {
            return std::make_tuple(m_placement, false);
        }

        auto const [contentHeight, contentWidth] = [this]()
        {
            if (auto&& tailOcclusionGrid = m_tailOcclusionGrid.get())
            {
                double contentHeight = tailOcclusionGrid.ActualHeight();
                double contentWidth = tailOcclusionGrid.ActualWidth();
                return std::make_tuple(contentHeight, contentWidth);
            }
            return std::make_tuple(0.0, 0.0);
        }();

        if (Target())
        {
            return DetermineEffectivePlacementTargeted(contentHeight, contentWidth);
        }
        else
        {
            return DetermineEffectivePlacementUntargeted(contentHeight, contentWidth);
        }
    }

    std::tuple<TeachingTipPlacementMode, bool> TeachingTip::DetermineEffectivePlacementTargeted(double contentHeight, double contentWidth)
    {
        // These variables will track which positions the tip will fit in. They all start true and are
        // flipped to false when we find a display condition that is not met.
        std::array<bool, 14> availability;
        availability.fill(true);
        availability[static_cast<size_t>(Mode::Auto)] = false;

        const double tipHeight = contentHeight + TailShortSideLength();
        const double tipWidth = contentWidth + TailShortSideLength();

        // We try to avoid having the tail touch the HeroContent so rule out positions where this would be required
        if (HeroContent())
        {
            if (auto&& heroContentBorder = m_heroContentBorder.get())
            {
                if (auto&& nonHeroContentRootGrid = m_nonHeroContentRootGrid.get())
                {
                    if (heroContentBorder.ActualHeight() > nonHeroContentRootGrid.ActualHeight() - TailLongSideActualLength())
                    {
                        availability[static_cast<size_t>(Mode::Left)] = false;
                        availability[static_cast<size_t>(Mode::Right)] = false;
                    }
                }
            }

            switch (HeroContentPlacement())
            {
            case TeachingTipHeroContentPlacementMode::Bottom:
                availability[static_cast<size_t>(Mode::Top)] = false;
                availability[static_cast<size_t>(Mode::TopRight)] = false;
                availability[static_cast<size_t>(Mode::TopLeft)] = false;
                availability[static_cast<size_t>(Mode::RightTop)] = false;
                availability[static_cast<size_t>(Mode::LeftTop)] = false;
                availability[static_cast<size_t>(Mode::Center)] = false;
                break;
            case TeachingTipHeroContentPlacementMode::Top:
                availability[static_cast<size_t>(Mode::Bottom)] = false;
                availability[static_cast<size_t>(Mode::BottomLeft)] = false;
                availability[static_cast<size_t>(Mode::BottomRight)] = false;
                availability[static_cast<size_t>(Mode::RightBottom)] = false;
                availability[static_cast<size_t>(Mode::LeftBottom)] = false;
                break;
            }
        }

        // When ShouldConstrainToRootBounds is true clippedTargetBounds == availableBoundsAroundTarget
        // We have to separate them because there are checks which care about both.
        auto const [clippedTargetBounds, availableBoundsAroundTarget] = DetermineSpaceAroundTarget();

        // If the edge of the target isn't in the window.
        if (clippedTargetBounds.Left < 0)
        {
            availability[static_cast<size_t>(Mode::LeftBottom)] = false;
            availability[static_cast<size_t>(Mode::Left)] = false;
            availability[static_cast<size_t>(Mode::LeftTop)] = false;
        }
        // If the right edge of the target isn't in the window.
        if (clippedTargetBounds.Right < 0)
        {
            availability[static_cast<size_t>(Mode::RightBottom)] = false;
            availability[static_cast<size_t>(Mode::Right)] = false;
            availability[static_cast<size_t>(Mode::RightTop)] = false;
        }
        // If the top edge of the target isn't in the window.
        if (clippedTargetBounds.Top < 0)
        {
            availability[static_cast<size_t>(Mode::TopLeft)] = false;
            availability[static_cast<size_t>(Mode::Top)] = false;
            availability[static_cast<size_t>(Mode::TopRight)] = false;
        }
        // If the bottom edge of the target isn't in the window
        if (clippedTargetBounds.Bottom < 0)
        {
            availability[static_cast<size_t>(Mode::BottomLeft)] = false;
            availability[static_cast<size_t>(Mode::Bottom)] = false;
            availability[static_cast<size_t>(Mode::BottomRight)] = false;
        }

        // If the horizontal midpoint is out of the window.
        if (clippedTargetBounds.Left < -m_targetBounds.Width / 2 ||
            clippedTargetBounds.Right < -m_targetBounds.Width / 2)
        {
            availability[static_cast<size_t>(Mode::TopLeft)] = false;
            availability[static_cast<size_t>(Mode::Top)] = false;
            availability[static_cast<size_t>(Mode::TopRight)] = false;
            availability[static_cast<size_t>(Mode::BottomLeft)] = false;
            availability[static_cast<size_t>(Mode::Bottom)] = false;
            availability[static_cast<size_t>(Mode::BottomRight)] = false;
            availability[static_cast<size_t>(Mode::Center)] = false;
        }

        // If the vertical midpoint is out of the window.
        if (clippedTargetBounds.Top < -m_targetBounds.Height / 2 ||
            clippedTargetBounds.Bottom < -m_targetBounds.Height / 2)
        {
            availability[static_cast<size_t>(Mode::LeftBottom)] = false;
            availability[static_cast<size_t>(Mode::Left)] = false;
            availability[static_cast<size_t>(Mode::LeftTop)] = false;
            availability[static_cast<size_t>(Mode::RightBottom)] = false;
            availability[static_cast<size_t>(Mode::Right)] = false;
            availability[static_cast<size_t>(Mode::RightTop)] = false;
            availability[static_cast<size_t>(Mode::Center)] = false;
        }

        // If the tip is too tall to fit between the top of the target and the top edge of the window or screen.
        if (tipHeight > availableBoundsAroundTarget.Top)
        {
            availability[static_cast<size_t>(Mode::Top)] = false;
            availability[static_cast<size_t>(Mode::TopRight)] = false;
            availability[static_cast<size_t>(Mode::TopLeft)] = false;
        }
        // If the total tip is too tall to fit between the center of the target and the top of the window.
        if (tipHeight > availableBoundsAroundTarget.Top + (m_targetBounds.Height / 2.0f))
        {
            availability[static_cast<size_t>(Mode::Center)] = false;
        }
        // If the tip is too tall to fit between the center of the target and the top edge of the window.
        if (contentHeight - MinimumTipEdgeToTailCenter() > availableBoundsAroundTarget.Top + (m_targetBounds.Height / 2.0f))
        {
            availability[static_cast<size_t>(Mode::RightTop)] = false;
            availability[static_cast<size_t>(Mode::LeftTop)] = false;
        }
        // If the tip is too tall to fit in the window when the tail is centered vertically on the target and the tip.
        if (contentHeight / 2.0f > availableBoundsAroundTarget.Top + (m_targetBounds.Height / 2.0f) ||
            contentHeight / 2.0f > availableBoundsAroundTarget.Bottom + (m_targetBounds.Height / 2.0f))
        {
            availability[static_cast<size_t>(Mode::Right)] = false;
            availability[static_cast<size_t>(Mode::Left)] = false;
        }
        // If the tip is too tall to fit between the center of the target and the bottom edge of the window.
        if (contentHeight - MinimumTipEdgeToTailCenter() > availableBoundsAroundTarget.Bottom + (m_targetBounds.Height / 2.0f))
        {
            availability[static_cast<size_t>(Mode::RightBottom)] = false;
            availability[static_cast<size_t>(Mode::LeftBottom)] = false;
        }
        // If the tip is too tall to fit between the bottom of the target and the bottom edge of the window.
        if (tipHeight > availableBoundsAroundTarget.Bottom)
        {
            availability[static_cast<size_t>(Mode::Bottom)] = false;
            availability[static_cast<size_t>(Mode::BottomLeft)] = false;
            availability[static_cast<size_t>(Mode::BottomRight)] = false;
        }

        // If the tip is too wide to fit between the left edge of the target and the left edge of the window.
        if (tipWidth > availableBoundsAroundTarget.Left)
        {
            availability[static_cast<size_t>(Mode::Left)] = false;
            availability[static_cast<size_t>(Mode::LeftTop)] = false;
            availability[static_cast<size_t>(Mode::LeftBottom)] = false;
        }
        // If the tip is too wide to fit between the center of the target and the left edge of the window.
        if (contentWidth - MinimumTipEdgeToTailCenter() > availableBoundsAroundTarget.Left + (m_targetBounds.Width / 2.0f))
        {
            availability[static_cast<size_t>(Mode::TopLeft)] = false;
            availability[static_cast<size_t>(Mode::BottomLeft)] = false;
        }
        // If the tip is too wide to fit in the window when the tail is centered horizontally on the target and the tip.
        if (contentWidth / 2.0f > availableBoundsAroundTarget.Left + (m_targetBounds.Width / 2.0f) ||
            contentWidth / 2.0f > availableBoundsAroundTarget.Right + (m_targetBounds.Width / 2.0f))
        {
            availability[static_cast<size_t>(Mode::Top)] = false;
            availability[static_cast<size_t>(Mode::Bottom)] = false;
            availability[static_cast<size_t>(Mode::Center)] = false;
        }
        // If the tip is too wide to fit between the center of the target and the right edge of the window.
        if (contentWidth - MinimumTipEdgeToTailCenter() > availableBoundsAroundTarget.Right + (m_targetBounds.Width / 2.0f))
        {
            availability[static_cast<size_t>(Mode::TopRight)] = false;
            availability[static_cast<size_t>(Mode::BottomRight)] = false;
        }
        // If the tip is too wide to fit between the right edge of the target and the right edge of the window.
        if (tipWidth > availableBoundsAroundTarget.Right)
        {
            availability[static_cast<size_t>(Mode::Right)] = false;
            availability[static_cast<size_t>(Mode::RightTop)] = false;
            availability[static_cast<size_t>(Mode::RightBottom)] = false;
        }

        auto const wantedDirection = GetFlowDirectionAdjustedPlacement(PreferredPlacement());
        auto const priorities = GetPlacementFallbackOrder(wantedDirection);

        for (auto const mode : priorities)
        {
            if (availability[static_cast<size_t>(mode)])
            {
                return std::make_tuple(mode, false);
            }
        }
        // The teaching tip wont fit anywhere, set tipDoesNotFit to indicate that we should not open.
        return std::make_tuple(Mode::Top, true);
    }

    std::tuple<TeachingTipPlacementMode, bool> TeachingTip::DetermineEffectivePlacementUntargeted(double height, double width)
    {
        auto window = ShouldConstrainToRootBounds() ? GetWindowBounds() : GetScreenBounds();
        bool fits = window.Height > height && window.Width > width;
        return { fits ? Mode::Bottom : Mode::Top, !fits };
    }

    std::tuple<Xaml::Thickness, Xaml::Thickness> TeachingTip::DetermineSpaceAroundTarget()
    {
        auto space = [target = m_targetBounds](Rect const& bounds) -> Xaml::Thickness
        {
            return { double(target.X) - bounds.X, double(target.Y) - bounds.Y,
                double(bounds.X) + bounds.Width - target.X - target.Width,
                double(bounds.Y) + bounds.Height - target.Y - target.Height };
        };
        auto window = space(GetWindowBounds());
        return { window, ShouldConstrainToRootBounds() ? window : space(GetScreenBounds()) };
    }

    TeachingTip::Rect TeachingTip::GetScreenBounds()
    {
        if (m_useTestScreen) return m_testScreen;
        if (auto owner = host(); owner && owner->window)
        {
            POINT origin{};
            MONITORINFO info{ sizeof(MONITORINFO) };
            auto monitor = MonitorFromWindow(owner->window, MONITOR_DEFAULTTONEAREST);
            if (GetMonitorInfoW(monitor, &info) && ClientToScreen(owner->window, &origin))
            {
                auto scale = static_cast<float>(XamlRoot().RasterizationScale());
                auto bounds = info.rcMonitor;
                return { float(bounds.left - origin.x) / scale, float(bounds.top - origin.y) / scale,
                    float(bounds.right - bounds.left) / scale, float(bounds.bottom - bounds.top) / scale };
            }
        }
        return GetWindowBounds();
    }

    TeachingTip::Rect TeachingTip::GetWindowBounds()
    {
        if (m_useTestWindow) return m_testWindow;
        if (auto const xamlRoot = this->XamlRoot())
        {
            return Rect{ 0, 0, xamlRoot.Size().Width, xamlRoot.Size().Height };
        }
        return Rect{ 0, 0, 0, 0 };
    }

    std::array<TeachingTipPlacementMode, 13> TeachingTip::GetPlacementFallbackOrder(TeachingTipPlacementMode preferredPlacement)
    {
        auto priorityList = std::array<TeachingTipPlacementMode, 13>();
        priorityList[0] = TeachingTipPlacementMode::Top;
        priorityList[1] = TeachingTipPlacementMode::Bottom;
        priorityList[2] = TeachingTipPlacementMode::Left;
        priorityList[3] = TeachingTipPlacementMode::Right;
        priorityList[4] = TeachingTipPlacementMode::TopLeft;
        priorityList[5] = TeachingTipPlacementMode::TopRight;
        priorityList[6] = TeachingTipPlacementMode::BottomLeft;
        priorityList[7] = TeachingTipPlacementMode::BottomRight;
        priorityList[8] = TeachingTipPlacementMode::LeftTop;
        priorityList[9] = TeachingTipPlacementMode::LeftBottom;
        priorityList[10] = TeachingTipPlacementMode::RightTop;
        priorityList[11] = TeachingTipPlacementMode::RightBottom;
        priorityList[12] = TeachingTipPlacementMode::Center;

        if (IsPlacementBottom(preferredPlacement))
        {
            // Swap to bottom > top
            std::swap(priorityList[0], priorityList[1]);
            std::swap(priorityList[4], priorityList[6]);
            std::swap(priorityList[5], priorityList[7]);
        }
        else if (IsPlacementLeft(preferredPlacement))
        {
            // swap to lateral > vertical
            std::swap(priorityList[0], priorityList[2]);
            std::swap(priorityList[1], priorityList[3]);
            std::swap(priorityList[4], priorityList[8]);
            std::swap(priorityList[5], priorityList[9]);
            std::swap(priorityList[6], priorityList[10]);
            std::swap(priorityList[7], priorityList[11]);
        }
        else if (IsPlacementRight(preferredPlacement))
        {
            // swap to lateral > vertical
            std::swap(priorityList[0], priorityList[2]);
            std::swap(priorityList[1], priorityList[3]);
            std::swap(priorityList[4], priorityList[8]);
            std::swap(priorityList[5], priorityList[9]);
            std::swap(priorityList[6], priorityList[10]);
            std::swap(priorityList[7], priorityList[11]);

            // swap to right > left
            std::swap(priorityList[0], priorityList[1]);
            std::swap(priorityList[4], priorityList[6]);
            std::swap(priorityList[5], priorityList[7]);
        }

        //Switch the preferred placement to first.
        auto const pivot = std::find_if(priorityList.begin(),
            priorityList.end(),
            [preferredPlacement](const TeachingTipPlacementMode mode) -> bool {
                return mode == preferredPlacement;
            });
        if (pivot != priorityList.end()) {
            std::rotate(priorityList.begin(), pivot, pivot + 1);
        }

        return priorityList;
    }

    double TeachingTip::TailLongSideActualLength()
    {
        if (auto&& tailPolygon = m_tailPolygon.get())
        {
            return std::max(tailPolygon.ActualHeight(), tailPolygon.ActualWidth());
        }
        return 0;
    }

    double TeachingTip::TailLongSideLength()
    {
        return TailLongSideActualLength() - (2 * static_cast<double>(s_tailOcclusionAmount));
    }

    double TeachingTip::TailShortSideLength()
    {
        if (auto&& tailPolygon = m_tailPolygon.get())
        {
            return std::min(tailPolygon.ActualHeight(), tailPolygon.ActualWidth()) - s_tailOcclusionAmount;
        }
        return 0;
    }

    double TeachingTip::MinimumTipEdgeToTailEdgeMargin()
    {
        if (auto&& tailOcclusionGrid = m_tailOcclusionGrid.get())
        {
            return tailOcclusionGrid.ColumnDefinitions().Size() > 1 ?
                tailOcclusionGrid.ColumnDefinitions().GetAt(1).ActualWidth() + s_tailOcclusionAmount
                : 0.0;
        }
        return 0;
    }

    double TeachingTip::MinimumTipEdgeToTailCenter()
    {
        if (auto&& tailOcclusionGrid = m_tailOcclusionGrid.get())
        {
            if (auto&& tailPolygon = m_tailPolygon.get())
            {
                return tailOcclusionGrid.ColumnDefinitions().Size() > 1 ?
                    tailOcclusionGrid.ColumnDefinitions().GetAt(0).ActualWidth() +
                    tailOcclusionGrid.ColumnDefinitions().GetAt(1).ActualWidth() +
                    (std::max(tailPolygon.ActualHeight(), tailPolygon.ActualWidth()) / 2)
                    : 0.0;
            }
        }
        return 0;
    }

    Xaml::CornerRadius TeachingTip::GetTeachingTipCornerRadius()
    {
        return CornerRadius();
    }
}
