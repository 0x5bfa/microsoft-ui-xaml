// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_TEACHINGTIPGEOMETRY)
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
#elif defined(WINUI_XAML_FROM_TEACHINGTIPPLACEMENT)
    bool TeachingTip::UpdateTail()
    {
        // An effective placement of auto indicates that no tail should be shown.
        auto const [placement, tipDoesNotFit] = DetermineEffectivePlacement();
        m_tail = placement;
        const auto tailVisibility = TailVisibility();
        if (tailVisibility == TeachingTipTailVisibility::Collapsed || (!Target() && tailVisibility != TeachingTipTailVisibility::Visible))
        {
            m_tail = TeachingTipPlacementMode::Auto;
        }

        if (placement != m_placement)
        {
            m_placement = placement;
            Notify(Hooks::onEffectivePlacement);
        }

        auto&& nullableTailOcclusionGrid = m_tailOcclusionGrid.get();

        auto const height = nullableTailOcclusionGrid ? static_cast<float>(nullableTailOcclusionGrid.ActualHeight()) : 0;
        auto const width = nullableTailOcclusionGrid ? static_cast<float>(nullableTailOcclusionGrid.ActualWidth()) : 0;

        auto const [firstColumnWidth, secondColumnWidth, nextToLastColumnWidth, lastColumnWidth] = [nullableTailOcclusionGrid]()
        {
            if (auto const columnDefinitions = nullableTailOcclusionGrid ? nullableTailOcclusionGrid.ColumnDefinitions() : nullptr)
            {
                auto const firstColumnWidth = columnDefinitions.Size() > 0 ? static_cast<float>(columnDefinitions.GetAt(0).ActualWidth()) : 0.0f;
                auto const secondColumnWidth = columnDefinitions.Size() > 1 ? static_cast<float>(columnDefinitions.GetAt(1).ActualWidth()) : 0.0f;
                auto const nextToLastColumnWidth = columnDefinitions.Size() > 1 ? static_cast<float>(columnDefinitions.GetAt(columnDefinitions.Size() - 2).ActualWidth()) : 0.0f;
                auto const lastColumnWidth = columnDefinitions.Size() > 0 ? static_cast<float>(columnDefinitions.GetAt(columnDefinitions.Size() - 1).ActualWidth()) : 0.0f;

                return std::make_tuple(firstColumnWidth, secondColumnWidth, nextToLastColumnWidth, lastColumnWidth);
            }
            return std::make_tuple(0.0f, 0.0f, 0.0f, 0.0f);
        }();

        auto const [firstRowHeight, secondRowHeight, nextToLastRowHeight, lastRowHeight] = [nullableTailOcclusionGrid]()
        {
            if (auto const rowDefinitions = nullableTailOcclusionGrid ? nullableTailOcclusionGrid.RowDefinitions() : nullptr)
            {
                auto const firstRowHeight = rowDefinitions.Size() > 0 ? static_cast<float>(rowDefinitions.GetAt(0).ActualHeight()) : 0.0f;
                auto const secondRowHeight = rowDefinitions.Size() > 1 ? static_cast<float>(rowDefinitions.GetAt(1).ActualHeight()) : 0.0f;
                auto const nextToLastRowHeight = rowDefinitions.Size() > 1 ? static_cast<float>(rowDefinitions.GetAt(rowDefinitions.Size() - 2).ActualHeight()) : 0.0f;
                auto const lastRowHeight = rowDefinitions.Size() > 0 ? static_cast<float>(rowDefinitions.GetAt(rowDefinitions.Size() - 1).ActualHeight()) : 0.0f;

                return std::make_tuple(firstRowHeight, secondRowHeight, nextToLastRowHeight, lastRowHeight);
            }
            return std::make_tuple(0.0f, 0.0f, 0.0f, 0.0f);
        }();

        UpdateSizeBasedTemplateSettings();

        switch (m_tail)
        {
        // An effective placement of auto means the tip should not display a tail.
        case TeachingTipPlacementMode::Auto:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width / 2, height / 2, 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"Untargeted", false);
            break;

        case TeachingTipPlacementMode::Top:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width / 2, height - lastRowHeight, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { (width / 2) - firstColumnWidth, 0.0f, 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"Top", false);
            break;

        case TeachingTipPlacementMode::Bottom:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width / 2, firstRowHeight, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { (width / 2) - firstColumnWidth, 0.0f, 0.0f });
            UpdateDynamicHeroContentPlacementToBottom();
            go_to_state(L"Bottom", false);
            break;

        case TeachingTipPlacementMode::Left:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width - lastColumnWidth, (height / 2), 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { 0.0f, (height / 2) - firstRowHeight, 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"Left", false);
            break;

        case TeachingTipPlacementMode::Right:
            TrySetCenterPoint(nullableTailOcclusionGrid, { firstColumnWidth, height / 2, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { 0.0f, (height / 2) - firstRowHeight, 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"Right", false);
            break;

        case TeachingTipPlacementMode::TopRight:
            TrySetCenterPoint(nullableTailOcclusionGrid, { firstColumnWidth + secondColumnWidth + 1, height - lastRowHeight, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { secondColumnWidth, 0.0f, 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"TopRight", false);
            break;

        case TeachingTipPlacementMode::TopLeft:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width - (nextToLastColumnWidth + lastColumnWidth + 1), height - lastRowHeight, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { width - (nextToLastColumnWidth + firstColumnWidth + lastColumnWidth), 0.0f, 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"TopLeft", false);
            break;

        case TeachingTipPlacementMode::BottomRight:
            TrySetCenterPoint(nullableTailOcclusionGrid, { firstColumnWidth + secondColumnWidth + 1, firstRowHeight, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { secondColumnWidth, 0.0f, 0.0f });
            UpdateDynamicHeroContentPlacementToBottom();
            go_to_state(L"BottomRight", false);
            break;

        case TeachingTipPlacementMode::BottomLeft:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width - (nextToLastColumnWidth + lastColumnWidth + 1), firstRowHeight, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { width - (nextToLastColumnWidth + firstColumnWidth + lastColumnWidth), 0.0f, 0.0f });
            UpdateDynamicHeroContentPlacementToBottom();
            go_to_state(L"BottomLeft", false);
            break;

        case TeachingTipPlacementMode::LeftTop:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width - lastColumnWidth,  height - (nextToLastRowHeight + lastRowHeight + 1), 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { 0.0f,  height - (nextToLastRowHeight + firstRowHeight + lastRowHeight), 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"LeftTop", false);
            break;

        case TeachingTipPlacementMode::LeftBottom:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width - lastColumnWidth, (firstRowHeight + secondRowHeight + 1), 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { 0.0f, secondRowHeight, 0.0f });
            UpdateDynamicHeroContentPlacementToBottom();
            go_to_state(L"LeftBottom", false);
            break;

        case TeachingTipPlacementMode::RightTop:
            TrySetCenterPoint(nullableTailOcclusionGrid, { firstColumnWidth, height - (nextToLastRowHeight + lastRowHeight + 1), 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { 0.0f, height - (nextToLastRowHeight + firstRowHeight + lastRowHeight), 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"RightTop", false);
            break;

        case TeachingTipPlacementMode::RightBottom:
            TrySetCenterPoint(nullableTailOcclusionGrid, { firstColumnWidth, (firstRowHeight + secondRowHeight + 1), 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { 0.0f, secondRowHeight, 0.0f });
            UpdateDynamicHeroContentPlacementToBottom();
            go_to_state(L"RightBottom", false);
            break;

        case TeachingTipPlacementMode::Center:
            TrySetCenterPoint(nullableTailOcclusionGrid, { width / 2, height - lastRowHeight, 0.0f });
            TrySetCenterPoint(m_tailEdgeBorder.get(), { (width / 2) - firstColumnWidth, 0.0f, 0.0f });
            UpdateDynamicHeroContentPlacementToTop();
            go_to_state(L"Center", false);
            break;

        default:
            break;
        }

        if (!Template()) UpdateDefaultTail();
        return tipDoesNotFit;
    }

    bool TeachingTip::PositionTargetedPopup()
    {
        const bool tipDoesNotFit = UpdateTail();
        auto const offset = PlacementMargin();

        auto const [tipHeight, tipWidth] = [this]()
        {
            if (auto&& tailOcclusionGrid = m_tailOcclusionGrid.get())
            {
                auto const tipHeight = tailOcclusionGrid.ActualHeight();
                auto const tipWidth = tailOcclusionGrid.ActualWidth();
                return std::make_tuple(tipHeight, tipWidth);
            }
            return std::make_tuple(0.0, 0.0);
        }();

        // Depending on the effective placement mode of the tip we use a combination of the tip's size, the target's position within the app, the target's
        // size, and the target offset property to determine the appropriate vertical and horizontal offsets of the popup that the tip is contained in.
        switch (m_placement)
        {
        case TeachingTipPlacementMode::Top:
            m_verticalOffset = (m_targetBounds.Y - tipHeight - offset.Top);
            m_horizontalOffset = ((((m_targetBounds.X * 2.0) + m_targetBounds.Width - tipWidth) / 2.0));
            break;

        case TeachingTipPlacementMode::Bottom:
            m_verticalOffset = (static_cast<double>(m_targetBounds.Y) + m_targetBounds.Height + offset.Bottom);
            m_horizontalOffset = ((((m_targetBounds.X * 2.0) + m_targetBounds.Width - tipWidth) / 2.0));
            break;

        case TeachingTipPlacementMode::Left:
            m_verticalOffset = (((m_targetBounds.Y * 2.0) + m_targetBounds.Height - tipHeight) / 2.0);
            m_horizontalOffset = (m_targetBounds.X - tipWidth - offset.Left);
            break;

        case TeachingTipPlacementMode::Right:
            m_verticalOffset = (((m_targetBounds.Y * 2.0) + m_targetBounds.Height - tipHeight) / 2.0);
            m_horizontalOffset = (static_cast<double>(m_targetBounds.X) + m_targetBounds.Width + offset.Right);
            break;

        case TeachingTipPlacementMode::TopRight:
            m_verticalOffset = (m_targetBounds.Y - tipHeight - offset.Top);
            m_horizontalOffset = (((((m_targetBounds.X * 2.0) + m_targetBounds.Width) / 2.0) - MinimumTipEdgeToTailCenter()));
            break;

        case TeachingTipPlacementMode::TopLeft:
            m_verticalOffset = (m_targetBounds.Y - tipHeight - offset.Top);
            m_horizontalOffset = (((((m_targetBounds.X * 2.0) + m_targetBounds.Width) / 2.0) - tipWidth + MinimumTipEdgeToTailCenter()));
            break;

        case TeachingTipPlacementMode::BottomRight:
            m_verticalOffset = (static_cast<double>(m_targetBounds.Y) + m_targetBounds.Height + offset.Bottom);
            m_horizontalOffset = (((((m_targetBounds.X * 2.0) + m_targetBounds.Width) / 2.0) - MinimumTipEdgeToTailCenter()));
            break;

        case TeachingTipPlacementMode::BottomLeft:
            m_verticalOffset = (static_cast<double>(m_targetBounds.Y) + m_targetBounds.Height + offset.Bottom);
            m_horizontalOffset = (((((m_targetBounds.X * 2.0) + m_targetBounds.Width) / 2.0) - tipWidth + MinimumTipEdgeToTailCenter()));
            break;

        case TeachingTipPlacementMode::LeftTop:
            m_verticalOffset = ((((m_targetBounds.Y * 2.0) + m_targetBounds.Height) / 2.0) - tipHeight + MinimumTipEdgeToTailCenter());
            m_horizontalOffset = (m_targetBounds.X - tipWidth - offset.Left);
            break;

        case TeachingTipPlacementMode::LeftBottom:
            m_verticalOffset = ((((m_targetBounds.Y * 2.0) + m_targetBounds.Height) / 2.0) - MinimumTipEdgeToTailCenter());
            m_horizontalOffset = (m_targetBounds.X - tipWidth - offset.Left);
            break;

        case TeachingTipPlacementMode::RightTop:
            m_verticalOffset = ((((m_targetBounds.Y * 2.0) + m_targetBounds.Height) / 2.0) - tipHeight + MinimumTipEdgeToTailCenter());
            m_horizontalOffset = (static_cast<double>(m_targetBounds.X) + m_targetBounds.Width + offset.Right);
            break;

        case TeachingTipPlacementMode::RightBottom:
            m_verticalOffset = ((((m_targetBounds.Y * 2.0) + m_targetBounds.Height) / 2.0) - MinimumTipEdgeToTailCenter());
            m_horizontalOffset = (static_cast<double>(m_targetBounds.X) + m_targetBounds.Width + offset.Right);
            break;

        case TeachingTipPlacementMode::Center:
            m_verticalOffset = (m_targetBounds.Y + (m_targetBounds.Height / 2.0) - tipHeight - offset.Top);
            m_horizontalOffset = ((((m_targetBounds.X * 2.0) + m_targetBounds.Width - tipWidth) / 2.0));
            break;

        default:
            throw hresult_invalid_argument();
        }
        return tipDoesNotFit;
    }

    bool TeachingTip::PositionUntargetedPopup()
    {
        auto const windowBoundsInCoreWindowSpace = GetWindowBounds();

        auto const [finalTipHeight, finalTipWidth] = [this]()
        {
            if (auto&& tailOcclusionGrid = m_tailOcclusionGrid.get())
            {
                auto const finalTipHeight = tailOcclusionGrid.ActualHeight();
                auto const finalTipWidth = tailOcclusionGrid.ActualWidth();
                return std::make_tuple(finalTipHeight, finalTipWidth);
            }
            return std::make_tuple(0.0, 0.0);
        }();

        const bool tipDoesNotFit = UpdateTail();

        auto const offset = PlacementMargin();

        // Depending on the effective placement mode of the tip we use a combination of the tip's size, the window's size, and the target
        // offset property to determine the appropriate vertical and horizontal offsets of the popup that the tip is contained in.
        switch (GetFlowDirectionAdjustedPlacement(PreferredPlacement()))
        {
        case TeachingTipPlacementMode::Auto:
        case TeachingTipPlacementMode::Bottom:
            m_verticalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Bottom));
            m_horizontalOffset = (UntargetedTipCenterPlacementOffset(windowBoundsInCoreWindowSpace.X, windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Left, offset.Right));
            break;

        case TeachingTipPlacementMode::Top:
            m_verticalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.Y, offset.Top));
            m_horizontalOffset = (UntargetedTipCenterPlacementOffset(windowBoundsInCoreWindowSpace.X, windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Left, offset.Right));
            break;

        case TeachingTipPlacementMode::Left:
            m_verticalOffset = (UntargetedTipCenterPlacementOffset(windowBoundsInCoreWindowSpace.Y, windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Top, offset.Bottom));
            m_horizontalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.X, offset.Left));
            break;

        case TeachingTipPlacementMode::Right:
            m_verticalOffset = (UntargetedTipCenterPlacementOffset(windowBoundsInCoreWindowSpace.Y, windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Top, offset.Bottom));
            m_horizontalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Right));
            break;

        case TeachingTipPlacementMode::TopRight:
            m_verticalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.Y, offset.Top));
            m_horizontalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Right));
            break;

        case TeachingTipPlacementMode::TopLeft:
            m_verticalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.Y, offset.Top));
            m_horizontalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.X, offset.Left));
            break;

        case TeachingTipPlacementMode::BottomRight:
            m_verticalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Bottom));
            m_horizontalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Right));
            break;

        case TeachingTipPlacementMode::BottomLeft:
            m_verticalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Bottom));
            m_horizontalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.X, offset.Left));
            break;

        case TeachingTipPlacementMode::LeftTop:
            m_verticalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.Y, offset.Top));
            m_horizontalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.X, offset.Left));
            break;

        case TeachingTipPlacementMode::LeftBottom:
            m_verticalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Bottom));
            m_horizontalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.X, offset.Left));
            break;

        case TeachingTipPlacementMode::RightTop:
            m_verticalOffset = (UntargetedTipNearPlacementOffset(windowBoundsInCoreWindowSpace.Y, offset.Top));
            m_horizontalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Right));
            break;

        case TeachingTipPlacementMode::RightBottom:
            m_verticalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Bottom));
            m_horizontalOffset = (UntargetedTipFarPlacementOffset(windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Right));
            break;

        case TeachingTipPlacementMode::Center:
            m_verticalOffset = (UntargetedTipCenterPlacementOffset(windowBoundsInCoreWindowSpace.Y, windowBoundsInCoreWindowSpace.Height, finalTipHeight, offset.Top, offset.Bottom));
            m_horizontalOffset = (UntargetedTipCenterPlacementOffset(windowBoundsInCoreWindowSpace.X, windowBoundsInCoreWindowSpace.Width, finalTipWidth, offset.Left, offset.Right));
            break;

        default:
            throw hresult_invalid_argument();
        }

        return tipDoesNotFit;
    }
#elif defined(WINUI_XAML_FROM_TEACHINGTIPPOPUP)
    void TeachingTip::UpdateIdle()
    {
        bool idle = IsIdle();
        if (std::exchange(m_idle, idle) != idle) Notify(Hooks::onIdleStatus);
    }

    void TeachingTip::QueueOpenChange()
    {
        if (m_queued || m_detaching) return;
        m_queued = true;
        auto change = [weak = get_weak()]
        {
            if (auto tip = weak.get())
            {
                tip->m_queued = false;
                if (tip->m_detaching) return;
                if (tip->IsOpen())
                {
                    if (tip->m_closing)
                    {
                        // Ignore a second request until the closing event and animation finish.
                        tip->IsOpen(false);
                    }
                    else if (!tip->m_open && tip->XamlRoot()) tip->Open();
                }
                else if (tip->m_open && !tip->m_closing) tip->RequestClose();
                tip->Notify(Hooks::onOpenedStatus);
            }
        };
        if (auto owner = host(); owner && owner->composition)
        {
            // Resolve the target bounds after this layout pass, on the next frame.
            auto token = std::make_shared<event_token>();
            *token = Media::CompositionTarget::Rendering([change, token](auto const&, auto const&)
            {
                Media::CompositionTarget::Rendering(*token);
                change();
            });
        }
        else
        {
            auto queue = DispatcherQueue();
            if (!queue || !queue.TryEnqueue(change)) change();
        }
    }

    void TeachingTip::Open()
    {
        ApplyTemplate();
        auto content = m_rootElement.get();
        auto xamlRoot = XamlRoot();
        if (!xamlRoot || !IsOpen() || m_open) return;
        if (!content)
        {
            IsOpen(false);
            return;
        }
        m_placement = Mode::Auto;
        m_reason = Reason::Programmatic;
        AttachTarget();
        auto size = xamlRoot.Size();
        content.Measure(size);
        auto desired = content.DesiredSize();
        content.Arrange({ 0, 0, desired.Width, desired.Height });
        if (!PositionPopup())
        {
            auto args = make_self<TeachingTipClosingEventArgs>(m_reason, nullptr);
            raise<TipHandler<Controls::TeachingTipClosingEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Closing",
                self().as<Controls::TeachingTip>(), args.as<Controls::TeachingTipClosingEventArgs>());
            args->Complete();
            RaiseClosed();
            IsOpen(false);
            return;
        }
        if (!IsOpen() || xamlRoot != XamlRoot()) return;
        if (auto owner = host()) m_previousFocus = owner->focused;
        m_open = true;
        try
        {
            ShowPopup();
            if (!m_open) return;
            m_rootChanged = xamlRoot.Changed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get(); tip && tip->m_open)
                {
                    tip->m_placement = Mode::Auto;
                    if (!tip->PositionPopup()) tip->IsOpen(false);
                }
            });
            m_themeChanged = element().ActualThemeChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get()) tip->UpdatePopupProperties();
            });
            if (auto rootContent = xamlRoot.Content())
                m_rootKey = rootContent.PreviewKeyDown(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
                {
                    if (auto tip = weak.get()) tip->OnKey(args, false);
                });
            m_tipKey = content.PreviewKeyDown(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
            {
                if (auto tip = weak.get()) tip->OnKey(args, true);
            });
            UpdateButtonsState();
            UpdatePopupProperties();
            Announce(true);
            if (IsLightDismissEnabled()) FocusTip(Xaml::FocusState::Programmatic);
            else if (auto previous = m_previousFocus.get()) previous.Focus(Xaml::FocusState::Programmatic);
            if (m_open && !m_closing) Animate(true);
        }
        catch (...)
        {
            FinishClose();
            throw;
        }
    }

    bool TeachingTip::PositionPopup()
    {
        if (m_positioning || !XamlRoot()) return true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ m_positioning };
        m_positioning = true;
        auto target = Target();
        if (target)
        {
            if (target.XamlRoot() && target.XamlRoot() != XamlRoot()) return false;
            m_targetBounds = node(target).absolute();
        }
        auto oldX = m_horizontalOffset;
        auto oldY = m_verticalOffset;
        if (target ? PositionTargetedPopup() : PositionUntargetedPopup()) return false;
        if (auto popup = m_popup.get())
        {
            popup.HorizontalOffset(m_horizontalOffset);
            popup.VerticalOffset(m_verticalOffset);
        }
        if (m_flyout.get())
        {
            auto content = m_rootElement.get();
            Controls::Canvas::SetLeft(content, m_horizontalOffset);
            Controls::Canvas::SetTop(content, m_verticalOffset);
        }
        if (m_open && (oldX != m_horizontalOffset || oldY != m_verticalOffset)) Notify(Hooks::onOffset);
        return true;
    }

    void TeachingTip::ShowPopup()
    {
        auto content = m_rootElement.get();
        if (auto factory = try_get_activation_factory<Primitives::Popup>())
        {
            auto popup = factory.ActivateInstance<Primitives::Popup>();
            popup.XamlRoot(XamlRoot());
            popup.ShouldConstrainToRootBounds(ShouldConstrainToRootBounds());
            popup.Child(content);
            m_popup.set(popup);
            popup.HorizontalOffset(m_horizontalOffset);
            popup.VerticalOffset(m_verticalOffset);
            m_popupClosed = popup.Closed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get()) tip->RequestClose(true);
            });

            // A separate light-dismiss popup lets us cancel or defer closing
            // before the tip itself disappears.
            auto indicator = factory.ActivateInstance<Primitives::Popup>();
            indicator.XamlRoot(XamlRoot());
            indicator.Child(Controls::Grid{});
            m_lightDismissPopup.set(indicator);
            UpdateLightDismiss();
            indicator.IsOpen(true);
            popup.IsOpen(true);
            Notify(Hooks::onOffset);
            return;
        }

        // Use the host's overlay stack when it only exposes Flyout presenters.
        Controls::Canvas canvas;
        canvas.Children().Append(content);
        Controls::Canvas::SetLeft(content, m_horizontalOffset);
        Controls::Canvas::SetTop(content, m_verticalOffset);
        Controls::Flyout flyout;
        flyout.Placement(Primitives::FlyoutPlacementMode::Full);
        flyout.Content(canvas);
        m_flyout.set(flyout);
        m_closingFlyout = flyout.Closing(auto_revoke,
            [weak = get_weak()](auto const&, Primitives::FlyoutBaseClosingEventArgs const& args)
        {
            if (auto tip = weak.get(); tip && tip->m_open)
            {
                args.Cancel(true);
                tip->LightDismiss();
            }
        });
        m_closedFlyout = flyout.Closed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->RequestClose(true);
        });
        m_dismissPointer = canvas.PointerPressed(auto_revoke,
            [weak = get_weak()](Object const& sender, Input::PointerRoutedEventArgs const& args)
        {
            if (auto tip = weak.get(); tip && args.OriginalSource() == sender && tip->IsLightDismissEnabled())
            {
                args.Handled(true);
                tip->LightDismiss();
            }
        });
        flyout.ShowAt(element());
        Notify(Hooks::onOffset);
    }

    void TeachingTip::UpdateLightDismiss()
    {
        auto indicator = m_lightDismissPopup.get();
        if (!indicator) return;
        m_dismissClosed.revoke();
        indicator.IsLightDismissEnabled(IsLightDismissEnabled());
        if (IsLightDismissEnabled())
            m_dismissClosed = indicator.Closed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get()) tip->LightDismiss();
            });
    }

    void TeachingTip::LightDismiss()
    {
        if (m_open && IsOpen() && IsLightDismissEnabled())
        {
            m_reason = Reason::LightDismiss;
            IsOpen(false);
        }
    }

    void TeachingTip::RequestClose(bool force)
    {
        if (force)
        {
            if (m_detaching) return;
            m_detaching = true;
            if (IsOpen()) IsOpen(false);
            FinishClose();
            m_detaching = false;
            return;
        }
        if (!m_open || m_closing) return;
        m_closing = true;
        m_animating = false;
        UpdateIdle();
        auto args = make_self<TeachingTipClosingEventArgs>(m_reason, [weak = get_weak(), generation = ++m_generation](bool cancel)
        {
            auto tip = weak.get();
            if (!tip || tip->m_generation != generation || !tip->m_open) return;
            if (!cancel) tip->Animate(false);
            else
            {
                tip->m_closing = false;
                tip->UpdateIdle();
                tip->m_reason = Reason::Programmatic;
                tip->IsOpen(true);
                if (auto indicator = tip->m_lightDismissPopup.get(); indicator && !indicator.IsOpen()) indicator.IsOpen(true);
            }
        });
        try
        {
            raise<TipHandler<Controls::TeachingTipClosingEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Closing",
                self().as<Controls::TeachingTip>(), args.as<Controls::TeachingTipClosingEventArgs>());
            args->Complete();
        }
        catch (...)
        {
            ++m_generation;
            m_closing = false;
            UpdateIdle();
            if (m_open) IsOpen(true);
            throw;
        }
    }

    void TeachingTip::FinishClose()
    {
        if (!std::exchange(m_open, false)) return;
        ++m_generation;
        m_rootChanged.revoke();
        m_rootKey.revoke();
        m_tipKey.revoke();
        m_themeChanged.revoke();
        m_dismissPointer.revoke();
        m_popupClosed.revoke();
        m_dismissClosed.revoke();
        m_closingFlyout.revoke();
        m_closedFlyout.revoke();
        if (auto popup = m_popup.get())
        {
            popup.IsOpen(false);
            popup.Child(nullptr);
            popup.XamlRoot(nullptr);
            m_popup.set(nullptr);
        }
        if (auto indicator = m_lightDismissPopup.get())
        {
            indicator.IsOpen(false);
            indicator.Child(nullptr);
            indicator.XamlRoot(nullptr);
            m_lightDismissPopup.set(nullptr);
        }
        if (auto flyout = m_flyout.get())
        {
            flyout.Hide();
            if (auto canvas = flyout.Content().try_as<Controls::Canvas>()) canvas.Children().Clear();
            flyout.Content(nullptr);
            m_flyout.set(nullptr);
        }
        if (auto grid = m_tailOcclusionGrid.get(); grid && node(grid).compositionVisual)
        {
            auto view = node(grid).GetVisualInternal();
            view.StopAnimation(L"Scale");
            view.Scale({ 1, 1, 1 });
        }
        m_animating = m_closing = false;
        UpdateIdle();
        if (std::exchange(m_placement, Mode::Auto) != Mode::Auto) Notify(Hooks::onEffectivePlacement);
        RaiseClosed();
        if (m_reason == Reason::CloseButton)
            if (auto previous = m_previousFocus.get()) previous.Focus(Xaml::FocusState::Programmatic);
        m_previousFocus = {};
        Announce(false);
    }

    void TeachingTip::RaiseClosed()
    {
        raise<TipHandler<Controls::TeachingTipClosedEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Closed",
            self().as<Controls::TeachingTip>(), make<TeachingTipClosedEventArgs>(m_reason));
    }

    void TeachingTip::UpdatePopupProperties()
    {
        using AP = Automation::AutomationProperties;
        auto content = m_rootElement.get();
        if (!content) return;
        auto popup = m_popup.get();
        Element surface = popup ? popup.as<Element>() : content;
        auto name = AP::GetName(self());
        AP::SetName(surface, name.empty() ? Title() : name);
        AP::SetAutomationId(surface, AP::GetAutomationId(self()));
        surface.RequestedTheme(ActualTheme());
    }

    void TeachingTip::Announce(bool opened)
    {
        auto current = peer.get();
        if (!current) return;
        using namespace Automation::Peers;
        if (opened)
        {
            auto name = Automation::AutomationProperties::GetName(self());
            current.RaiseNotificationEvent(AutomationNotificationKind::Other, AutomationNotificationProcessing::CurrentThenMostRecent,
                notification(name.empty() ? Title() : name), L"TeachingTipOpenedActivityId");
        }
        auto eventId = opened ? AutomationEvents::WindowOpened : AutomationEvents::WindowClosed;
        if (IsLightDismissEnabled() && Peer::ListenerExists(eventId)) current.RaiseAutomationEvent(eventId);
    }

    bool TeachingTip::FocusTip(Xaml::FocusState state)
    {
        if (IsLightDismissEnabled())
        {
            auto first = [&](auto&& find, Visual const& item) -> bool
            {
                if (!item || item.Visibility() != Xaml::Visibility::Visible) return false;
                auto control = item.try_as<Controls::Control>();
                if (control && control.IsTabStop() && control.IsEnabled() && control.Focus(state)) return true;
                for (auto const& child : node(item).children()) if (find(find, child)) return true;
                return false;
            };
            if (first(first, m_rootElement.get())) return true;
        }
        auto close = GetTemplateChild(CloseButtonContent() ? L"CloseButton" : L"AlternateCloseButton").try_as<Controls::Button>();
        return close && close.Visibility() == Xaml::Visibility::Visible && close.Focus(state);
    }

    void TeachingTip::OnKey(Input::KeyRoutedEventArgs const& args, bool fromPopup)
    {
        using Key = winrt::Windows::System::VirtualKey;
        if (args.Handled() || !m_open) return;
        if (args.Key() == Key::Escape && IsLightDismissEnabled())
        {
            args.Handled(true);
            LightDismiss();
        }
        else if (args.Key() == Key::F6)
        {
            if (fromPopup)
            {
                if (auto previous = m_previousFocus.get())
                    args.Handled(previous.Focus(Xaml::FocusState::Programmatic));
            }
            else
            {
                if (auto owner = host()) m_previousFocus = owner->focused;
                args.Handled(FocusTip(Xaml::FocusState::Keyboard));
            }
        }
    }

    void TeachingTip::Animate(bool expanding)
    {
        auto generation = ++m_generation;
        auto grid = m_tailOcclusionGrid.get();
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        auto duration = expanding ? m_expandDuration : m_contractDuration;
        if (!enabled || !grid || !host() || !host()->composition || duration <= Hooks::Duration::zero())
        {
            AnimationCompleted(expanding, generation);
            return;
        }
        m_animating = true;
        UpdateIdle();
        if (generation != m_generation) return;
        auto view = node(grid).GetVisualInternal();
        auto compositor = view.Compositor();
        auto batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
        auto easing = expanding ? m_expandEasing.get() : m_contractEasing.get();
        if (!easing)
            easing = expanding ? compositor.CreateCubicBezierEasingFunction({ .1f, .9f }, { .2f, 1.f }) :
                compositor.CreateCubicBezierEasingFunction({ .7f, 0.f }, { 1.f, .5f });
        auto scale = compositor.CreateVector3KeyFrameAnimation();
        scale.Duration(duration);
        Vector smallScale{ 20.f / std::max(float(grid.ActualWidth()), 1.f), 20.f / std::max(float(grid.ActualHeight()), 1.f), 1 };
        Vector normal{ 1, 1, 1 };
        scale.InsertKeyFrame(0, expanding ? Vector{ std::min(.01f, smallScale.x), std::min(.01f, smallScale.y), 1 } : normal);
        scale.InsertKeyFrame(1, expanding ? normal : smallScale, easing);
        view.StartAnimation(L"Scale", scale);
        if (auto body = m_contentRootGrid.get())
        {
            auto visual = node(body).GetVisualInternal();
            auto elevation = compositor.CreateScalarKeyFrameAnimation();
            elevation.Duration(duration);
            elevation.InsertKeyFrame(0, expanding ? .01f : m_contentElevation);
            elevation.InsertKeyFrame(1, expanding ? m_contentElevation : .01f, easing);
            visual.StartAnimation(L"Offset.Z", elevation);
        }
        batch.Completed([weak = get_weak(), expanding, generation](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->AnimationCompleted(expanding, generation);
        });
        batch.End();
    }

    void TeachingTip::AnimationCompleted(bool expanding, uint64_t generation)
    {
        if (generation != m_generation) return;
        m_animating = false;
        UpdateIdle();
        if (!expanding) FinishClose();
        else if (m_open && IsOpen())
        {
            auto args = make<TeachingTipOpenedEventArgs>();
            raise<TipHandler<Controls::TeachingTipOpenedEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Opened",
                self().as<Controls::TeachingTip>(), args);
        }
    }
#elif defined(WINUI_XAML_FROM_TEACHINGTIPTEMPLATE)
    TeachingTip::Visual TeachingTip::default_content()
    {
        UpdateDefaultBrushes();
        Controls::Border container;
        container.Name(L"Container");
        get_self<Xaml::implementation::FrameworkElement>(container.as<Element>())->scopeRoot = true;
        Controls::Grid root;
        root.Name(L"TailOcclusionGrid");
        root.MinHeight(40);
        root.MaxHeight(520);
        root.MinWidth(320);
        root.MaxWidth(336);
        container.Child(root);
        for (double size : { 8., 10., 0., 10., 8. })
        {
            Xaml::GridLength length = size ? Xaml::GridLength{ size, GridUnitType::Pixel } : Xaml::GridLength{ 1, GridUnitType::Star };
            Controls::ColumnDefinition column;
            Controls::RowDefinition row;
            column.Width(length);
            row.Height(length);
            root.ColumnDefinitions().Append(column);
            root.RowDefinitions().Append(row);
        }

        Controls::Grid content;
        content.Name(L"ContentRootGrid");
        Controls::Grid::SetRow(content, 1);
        Controls::Grid::SetColumn(content, 1);
        Controls::Grid::SetRowSpan(content, 3);
        Controls::Grid::SetColumnSpan(content, 3);
        root.Children().Append(content);
        template_binding(content, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        template_binding(content, Controls::Grid::BorderBrushProperty(), BorderBrushProperty());
        template_binding(content, Controls::Grid::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(content, Controls::Grid::CornerRadiusProperty(), CornerRadiusProperty());
        for (int i = 0; i < 3; ++i)
        {
            Controls::RowDefinition row;
            row.Height({ 1, GridUnitType::Auto });
            content.RowDefinitions().Append(row);
        }
        Controls::Border hero;
        hero.Name(L"HeroContentBorder");
        hero.Child(HeroContent());
        content.Children().Append(hero);

        Controls::Grid body;
        body.Name(L"NonHeroContentRootGrid");
        Controls::Grid::SetRow(body, 1);
        content.Children().Append(body);
        Controls::StackPanel stack;
        stack.Margin({ 16, 14, 16, 16 });
        body.Children().Append(stack);
        Controls::Grid heading;
        stack.Children().Append(heading);
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            heading.ColumnDefinitions().Append(column);
        }
        Controls::Border icon;
        icon.Name(L"IconPresenter");
        icon.Margin({ 0, 0, 8, 0 });
        heading.Children().Append(icon);
        Controls::StackPanel titles;
        titles.Name(L"TitlesStackPanel");
        Controls::Grid::SetColumn(titles, 1);
        heading.Children().Append(titles);
        for (bool title : { true, false })
        {
            Controls::TextBlock label;
            label.Name(title ? L"TitleTextBlock" : L"SubtitleTextBlock");
            label.TextWrapping(TextWrapping::WrapWholeWords);
            template_binding(label, Controls::TextBlock::TextProperty(), title ? TitleProperty() : SubtitleProperty());
            template_binding(label, Controls::TextBlock::ForegroundProperty(), ForegroundProperty());
            titles.Children().Append(label);
        }
        Controls::ContentPresenter presenter;
        presenter.Name(L"MainContentPresenter");
        presenter.Margin({ 0, 12, 0, 0 });
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        stack.Children().Append(presenter);

        Controls::Grid footer;
        stack.Children().Append(footer);
        for (bool action : { true, false })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, GridUnitType::Star });
            footer.ColumnDefinitions().Append(column);
            Controls::Button button;
            button.Name(action ? L"ActionButton" : L"CloseButton");
            button.Margin(action ? Xaml::Thickness{ 0, 12, 4, 0 } : Xaml::Thickness{ 4, 12, 0, 0 });
            template_binding(button, StyleProperty(), action ? ActionButtonStyleProperty() : CloseButtonStyleProperty());
            template_binding(button, ContentProperty(), action ? ActionButtonContentProperty() : CloseButtonContentProperty());
            template_binding(button, Primitives::ButtonBase::CommandProperty(),
                action ? ActionButtonCommandProperty() : CloseButtonCommandProperty());
            template_binding(button, Primitives::ButtonBase::CommandParameterProperty(),
                action ? ActionButtonCommandParameterProperty() : CloseButtonCommandParameterProperty());
            Controls::Grid::SetColumn(button, action ? 0 : 1);
            footer.Children().Append(button);
        }
        Controls::Button alternate;
        alternate.Name(L"AlternateCloseButton");
        alternate.Content(box_value(hstring(L"\x00D7")));
        alternate.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        alternate.VerticalAlignment(Xaml::VerticalAlignment::Top);
        alternate.Width(32);
        alternate.Height(32);
        body.Children().Append(alternate);

        Shapes::Polygon tail;
        tail.Name(L"TailPolygon");
        tail.StrokeThickness(1);
        template_binding(tail, Shapes::Shape::FillProperty(), BackgroundProperty());
        template_binding(tail, Shapes::Shape::StrokeProperty(), BorderBrushProperty());
        root.Children().Append(tail);
        return container;
    }

    void TeachingTip::UpdateDefaultTail()
    {
        auto tail = m_tailPolygon.get();
        if (!tail) return;
        auto show = m_tail != Mode::Auto;
        tail.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (!show) return;
        bool top = IsPlacementTop(m_tail) || m_tail == Mode::Center;
        bool bottom = IsPlacementBottom(m_tail);
        bool left = IsPlacementLeft(m_tail);
        bool vertical = top || bottom;
        bool nearEdge = m_tail == Mode::TopRight || m_tail == Mode::BottomRight ||
            m_tail == Mode::LeftBottom || m_tail == Mode::RightBottom;
        bool farEdge = m_tail == Mode::TopLeft || m_tail == Mode::BottomLeft ||
            m_tail == Mode::LeftTop || m_tail == Mode::RightTop;
        Controls::Grid::SetRow(tail, vertical ? (top ? 4 : 0) : 2);
        Controls::Grid::SetColumn(tail, vertical ? 2 : (left ? 4 : 0));
        using H = Xaml::HorizontalAlignment;
        using V = Xaml::VerticalAlignment;
        tail.HorizontalAlignment(vertical ? (nearEdge ? H::Left : farEdge ? H::Right : H::Center) : (left ? H::Right : H::Left));
        tail.VerticalAlignment(vertical ? (top ? V::Bottom : V::Top) : (nearEdge ? V::Top : farEdge ? V::Bottom : V::Center));
        tail.Width(vertical ? 20 : 10);
        tail.Height(vertical ? 10 : 20);
        Media::PointCollection points;
        auto point = [&](float x, float y) { points.Append({ x, y }); };
        if (vertical)
        {
            point(0, top ? 0.f : 10.f);
            point(10, top ? 10.f : 0.f);
            point(20, top ? 0.f : 10.f);
        }
        else
        {
            point(left ? 0.f : 10.f, 0);
            point(left ? 10.f : 0.f, 10);
            point(left ? 0.f : 10.f, 20);
        }
        tail.Points(points);
    }

    void TeachingTip::UpdateText()
    {
        go_to_state(Title().empty() ? L"CollapseTitleTextBlock" : L"ShowTitleTextBlock", false);
        go_to_state(Subtitle().empty() ? L"CollapseSubtitleTextBlock" : L"ShowSubtitleTextBlock", false);
        if (applied && !Template())
        {
            GetTemplateChild(L"TitleTextBlock").as<Element>().Visibility(Title().empty() ?
                Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
            GetTemplateChild(L"SubtitleTextBlock").as<Element>().Visibility(Subtitle().empty() ?
                Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
        }
    }

    void TeachingTip::OnContentChanged(Object const&, Object const& next)
    {
        go_to_state(next ? L"Content" : L"NoContent", false);
        if (applied && !Template())
            GetTemplateChild(L"MainContentPresenter").as<Element>().Visibility(
                next ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
    }

    void TeachingTip::UpdateIcon()
    {
        auto settings = TemplateSettings();
        if (!settings) return;
        auto source = IconSource();
        auto icon = source ? source.CreateIconElement() : nullptr;
        settings.IconElement(icon);
        go_to_state(icon ? L"Icon" : L"NoIcon", false);
        if (applied && !Template())
        {
            auto presenter = GetTemplateChild(L"IconPresenter").as<Controls::Border>();
            presenter.Child(icon);
            presenter.Visibility(icon ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
    }

    void TeachingTip::UpdateButtonsState()
    {
        auto action = ActionButtonContent(), close = CloseButtonContent();
        bool header = !close && !IsLightDismissEnabled();
        go_to_state(IsLightDismissEnabled() ? L"LightDismiss" : L"NormalDismiss", false);
        go_to_state(action && close ? L"BothButtonsVisible" : action ? L"ActionButtonVisible" :
            close ? L"CloseButtonVisible" : L"NoButtonsVisible", false);
        go_to_state(header ? L"HeaderCloseButton" : L"FooterCloseButton", false);
        auto button = [&](hstring const& name, Object const& content)
        {
            if (auto part = GetTemplateChild(name).try_as<Controls::Button>())
            {
                Automation::AutomationProperties::SetName(part, unbox_value_or<hstring>(content, hstring{}));
                if (!Template())
                {
                    part.Visibility(content ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
                    Controls::Grid::SetColumn(part, name == L"CloseButton" && action ? 1 : 0);
                    Controls::Grid::SetColumnSpan(part, action && close ? 1 : 2);
                }
            }
        };
        button(L"ActionButton", action);
        button(L"CloseButton", close);
        if (applied && !Template())
        {
            GetTemplateChild(L"AlternateCloseButton").as<Element>().Visibility(
                header ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            GetTemplateChild(L"TitlesStackPanel").as<Element>().Margin({ 0, 0, header ? 28. : 0., 0 });
        }
    }

    void TeachingTip::UpdateHero(Hero placement)
    {
        auto previous = std::exchange(m_heroPlacement, placement);
        bool bottom = placement == Hero::Bottom;
        go_to_state(bottom ? L"HeroContentBottom" : L"HeroContentTop", false);
        if (auto hero = m_heroContentBorder.get(); hero && !Template()) Controls::Grid::SetRow(hero, bottom ? 2 : 0);
        if (previous != placement) Notify(Hooks::onEffectiveHeroContentPlacement);
    }

    void TeachingTip::UpdateDynamicHeroContentPlacementToTop()
    {
        if (HeroContentPlacement() == Hero::Auto) UpdateHero(Hero::Top);
    }

    void TeachingTip::UpdateDynamicHeroContentPlacementToBottom()
    {
        if (HeroContentPlacement() == Hero::Auto) UpdateHero(Hero::Bottom);
    }

    void TeachingTip::UpdateSizeBasedTemplateSettings()
    {
        auto const templateSettingsRef = TemplateSettings();
        if (!templateSettingsRef)
        {
            return;
        }

        auto const& templateSettings = templateSettingsRef;
        auto const [width, height] = [this]()
        {
            if (auto&& contentRootGrid = m_contentRootGrid.get())
            {
                auto const width = contentRootGrid.ActualWidth();
                auto const height = contentRootGrid.ActualHeight();
                return std::make_tuple(width, height);
            }
            return std::make_tuple(0.0, 0.0);
        }();

        switch (m_tail)
        {
        case TeachingTipPlacementMode::Top:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Bottom:
            templateSettings.TopRightHighlightMargin(BottomPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(BottomPlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Left:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(LeftEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Right:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(RightEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::TopLeft:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::TopRight:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::BottomLeft:
            templateSettings.TopRightHighlightMargin(BottomLeftPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(BottomLeftPlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::BottomRight:
            templateSettings.TopRightHighlightMargin(BottomRightPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(BottomRightPlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::LeftTop:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(LeftEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::LeftBottom:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(LeftEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::RightTop:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(RightEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::RightBottom:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(RightEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Auto:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Center:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        }
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TeachingTipAutomationPeer/TeachingTipAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void TeachingTip::UpdateDefaultBrushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"TeachingTipForegroundBrush", { 228, 0, 0, 0 }, { 255, 255, 255, 255 });
        brushes.set(BackgroundDescriptor, L"TeachingTipBackgroundBrush", { 255, 252, 252, 252 }, { 255, 44, 44, 44 });
        brushes.set(BorderBrushDescriptor, L"TeachingTipBorderBrush", { 15, 0, 0, 0 }, { 51, 0, 0, 0 });
    }

    TeachingTip::TeachingTip()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::TeachingTip>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, Controls::TeachingTipTemplateSettings{});
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(BorderThicknessDescriptor, box_value(Xaml::Thickness{ 1, 1, 1, 1 }));
        initialize(CornerRadiusDescriptor, box_value(Xaml::CornerRadius{ 8, 8, 8, 8 }));
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get(); tip && tip->IsOpen()) tip->QueueOpenChange();
        });
        auto automationChanged = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->UpdatePopupProperties();
        };
        RegisterPropertyChangedCallback(Automation::AutomationProperties::NameProperty(), automationChanged);
        RegisterPropertyChangedCallback(Automation::AutomationProperties::AutomationIdProperty(), automationChanged);
    }

    TeachingTip::Peer TeachingTip::OnCreateAutomationPeer()
    {
        return Automation::Peers::TeachingTipAutomationPeer(self().as<Controls::TeachingTip>());
    }

    void TeachingTip::paint(Surface& surface, Rect const& area, double alpha)
    {
        // All chrome belongs to the detached popup subtree, never to the inline anchor.
        if (Template()) ContentControl::paint(surface, area, alpha);
    }

    void TeachingTip::DisconnectTemplate()
    {
        m_sizeChanged.revoke();
        m_closeClick.revoke();
        m_altClick.revoke();
        m_actionClick.revoke();
        m_tailOcclusionGrid.set(nullptr);
        m_contentRootGrid.set(nullptr);
        m_nonHeroContentRootGrid.set(nullptr);
        m_heroContentBorder.set(nullptr);
        m_tailPolygon.set(nullptr);
        m_tailEdgeBorder.set(nullptr);
        m_rootElement.set(nullptr);
    }

    void TeachingTip::OnApplyTemplate()
    {
        ContentControl::OnApplyTemplate();
        DisconnectTemplate();
        auto container = GetTemplateChild(L"Container").try_as<Controls::Border>();
        if (!container) return;
        auto content = container.Child().try_as<Element>();
        if (!content) return;

        m_rootElement.set(content);
        m_tailOcclusionGrid.set(GetTemplateChild(L"TailOcclusionGrid").try_as<Controls::Grid>());
        m_contentRootGrid.set(GetTemplateChild(L"ContentRootGrid").try_as<Controls::Grid>());
        m_nonHeroContentRootGrid.set(GetTemplateChild(L"NonHeroContentRootGrid").try_as<Controls::Grid>());
        m_heroContentBorder.set(GetTemplateChild(L"HeroContentBorder").try_as<Controls::Border>());
        m_tailPolygon.set(GetTemplateChild(L"TailPolygon").try_as<Shapes::Polygon>());
        m_tailEdgeBorder.set(GetTemplateChild(L"TailEdgeBorder").try_as<Controls::Grid>());

        // Keep VSM and GetTemplateChild resolving the original template names
        // after reparenting the content into a separate popup tree.
        auto scope = get_self<Xaml::implementation::FrameworkElement>(container.as<Element>());
        auto remember = [&](auto&& visit, Visual const& current) -> void
        {
            if (auto part = current.try_as<Element>())
            {
                auto impl = get_self<Xaml::implementation::FrameworkElement>(part);
                if (impl->scopeRoot && part != content) return;
                if (!part.Name().empty())
                    scope->namedObjects[part.Name()] = [weak = make_weak(part)]() -> Object { return weak.get(); };
            }
            for (auto const& child : node(current).children()) visit(visit, child);
        };
        remember(remember, content);
        container.Child(nullptr);
        if (auto grid = m_tailOcclusionGrid.get())
            m_sizeChanged = grid.SizeChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get(); tip && tip->m_open && !tip->m_positioning)
                {
                    tip->m_placement = Mode::Auto;
                    if (!tip->PositionPopup()) tip->IsOpen(false);
                }
            });

        if (auto grid = m_contentRootGrid.get())
        {
            Automation::AutomationProperties::SetLocalizedLandmarkType(grid, bar_resource(L"TeachingTipCustomLandmarkName", L"Tip"));
            UpdateShadow();
            UpdateElevation(grid, m_contentElevation);
        }

        UpdateElevation(m_tailPolygon.get(), m_tailElevation);
        auto close = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get())
            {
                using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::TeachingTip, Object>;
                tip->raise<Handler>(L"Microsoft.UI.Xaml.Controls.TeachingTip.CloseButtonClick",
                    tip->self().as<Controls::TeachingTip>(), nullptr);
                tip->m_reason = Reason::CloseButton;
                tip->IsOpen(false);
            }
        };
        if (auto button = GetTemplateChild(L"CloseButton").try_as<Controls::Button>())
            m_closeClick = button.Click(auto_revoke, close);
        if (auto alternate = GetTemplateChild(L"AlternateCloseButton").try_as<Controls::Button>())
        {
            Automation::AutomationProperties::SetName(alternate, bar_resource(L"TeachingTipAlternateCloseButtonName", L"Close"));
            Controls::ToolTip tooltip;
            tooltip.Content(box_value(bar_resource(L"TeachingTipAlternateCloseButtonTooltip", L"Close")));
            Controls::ToolTipService::SetToolTip(alternate, tooltip);
            m_altClick = alternate.Click(auto_revoke, close);
        }
        if (auto action = GetTemplateChild(L"ActionButton").try_as<Controls::Button>())
        {
            m_actionClick = action.Click(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get())
                {
                    using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::TeachingTip, Object>;
                    tip->raise<Handler>(L"Microsoft.UI.Xaml.Controls.TeachingTip.ActionButtonClick",
                        tip->self().as<Controls::TeachingTip>(), nullptr);
                }
            });
        }
        UpdateText();
        UpdateButtonsState();
        UpdateIcon();
        UpdateHero(HeroContentPlacement());
        OnContentChanged(nullptr, Content());
    }

    void TeachingTip::UpdateElevation(Visual const& part, float value)
    {
        if (!part) return;
        auto offset = part.Translation();
        offset.z = value;
        part.Translation(offset);
    }

    void TeachingTip::UpdateShadow()
    {
        if (auto grid = m_contentRootGrid.get())
        {
            if (!m_shadow) grid.Shadow(nullptr);
            else if (!grid.Shadow()) grid.Shadow(Media::ThemeShadow{});
        }
    }

    void TeachingTip::AttachTarget()
    {
        m_targetUnloaded.revoke();
        m_targetLayout.revoke();
        auto target = Target();
        if (!target || target == element()) return;
        m_targetUnloaded = target.Unloaded(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->RequestClose(true);
        });
        if (!m_follow) return;
        m_targetLayout = target.LayoutUpdated(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get(); tip && tip->m_open && tip->Target() &&
                tip->m_targetBounds != node(tip->Target()).absolute())
            {
                tip->m_placement = Mode::Auto;
                if (!tip->PositionPopup()) tip->IsOpen(false);
            }
        });
    }

    void TeachingTip::loaded(bool live, bool deferred)
    {
        ContentControl::loaded(live, deferred);
        if (!live && (m_open || IsOpen())) RequestClose(true);
    }

    void TeachingTip::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            if (m_open) RequestClose(true);
            DisconnectTemplate();
        }
        if (applied && !Template() && (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor ||
            &key == &ContentTemplateSelectorDescriptor))
        {
            // Keep the bound presenter in the popup when content changes.
            Control::replaced(key, old, next);
            if (&key == &ContentDescriptor) overridable().OnContentChanged(old, next);
            else if (&key == &ContentTemplateDescriptor)
                overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            else overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(),
                next.try_as<Controls::DataTemplateSelector>());
            return;
        }
        ContentControl::replaced(key, old, next);
        if (&key == &ActualThemeDescriptor && applied && !Template()) UpdateDefaultBrushes();
        if (&key == &IsOpenDescriptor)
        {
            if (!m_detaching) QueueOpenChange();
            return;
        }
        if (&key == &TargetDescriptor) AttachTarget();
        if (&key == &TitleDescriptor || &key == &SubtitleDescriptor)
        {
            auto control = self().as<Controls::TeachingTip>();
            bool title = &key == &TitleDescriptor;
            auto visibility = [&] { return title ? Hooks::GetTitleVisibility(control) : Hooks::GetSubtitleVisibility(control); };
            auto before = visibility();
            UpdateText();
            UpdatePopupProperties();
            if (before != visibility()) Notify(title ? Hooks::onTitleVisibility : Hooks::onSubtitleVisibility);
        }
        if (&key == &ActionButtonContentDescriptor || &key == &CloseButtonContentDescriptor || &key == &IsLightDismissEnabledDescriptor)
            UpdateButtonsState();
        if (&key == &IsLightDismissEnabledDescriptor) UpdateLightDismiss();
        if (&key == &IconSourceDescriptor) UpdateIcon();
        if (&key == &HeroContentPlacementDescriptor) UpdateHero(HeroContentPlacement());
        if (&key == &HeroContentDescriptor && applied && !Template())
            if (auto hero = m_heroContentBorder.get()) hero.Child(HeroContent());
        if (&key == &TargetDescriptor || &key == &PreferredPlacementDescriptor || &key == &PlacementMarginDescriptor ||
            &key == &ShouldConstrainToRootBoundsDescriptor || &key == &FlowDirectionDescriptor ||
            &key == &TailVisibilityDescriptor || &key == &HeroContentDescriptor || &key == &HeroContentPlacementDescriptor)
        {
            m_placement = Mode::Auto;
            if (m_open && !PositionPopup()) IsOpen(false);
        }
    }

    bool TeachingTip::DefaultShouldConstrainToRootBounds() { return true; }

    Xaml::Thickness TeachingTip::inset() { return {}; }

    bool TeachingTip::IsIdle() const noexcept { return !m_animating && !m_closing; }

    void TeachingTip::Notify(event<Hooks::Handler>& handler)
    {
        if (handler) handler(self().as<Controls::TeachingTip>(), nullptr);
    }

    void TeachingTip::TrySetCenterPoint(Visual const& element, Vector const& center)
    {
        if (element) element.CenterPoint(center);
    }

    double TeachingTip::TopLeftCornerRadius() { return GetTeachingTipCornerRadius().TopLeft; }

    double TeachingTip::TopRightCornerRadius() { return GetTeachingTipCornerRadius().TopRight; }

    Xaml::Thickness TeachingTip::BottomPlacementTopRightHighlightMargin(double width, double height) { return { (width / 2) + (TailShortSideLength() - 1.0), 0, (TopRightCornerRadius() - 1.0), 0 }; }

    Xaml::Thickness TeachingTip::BottomRightPlacementTopRightHighlightMargin(double width, double height) { return { MinimumTipEdgeToTailEdgeMargin() + TailLongSideLength() - 1.0, 0, (TopRightCornerRadius() - 1.0), 0 }; }

    Xaml::Thickness TeachingTip::BottomLeftPlacementTopRightHighlightMargin(double width, double height) { return { width - (MinimumTipEdgeToTailEdgeMargin() + 1.0), 0, (TopRightCornerRadius() - 1.0), 0 }; }

    Xaml::Thickness TeachingTip::BottomPlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 0, (width / 2) + (TailShortSideLength() - 1.0), 0 }; }

    Xaml::Thickness TeachingTip::BottomRightPlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 0, width - (MinimumTipEdgeToTailEdgeMargin() + 1.0), 0 }; }

    Xaml::Thickness TeachingTip::BottomLeftPlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 0, MinimumTipEdgeToTailEdgeMargin() + TailLongSideLength() - 1.0, 0 }; }

    Xaml::Thickness TeachingTip::TopEdgePlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 1, (TopRightCornerRadius() - 1.0), 0 }; }

    Xaml::Thickness TeachingTip::LeftEdgePlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 1, (TopRightCornerRadius() - 2.0), 0 }; }

    Xaml::Thickness TeachingTip::RightEdgePlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 2.0), 1, (TopRightCornerRadius() - 1.0), 0 }; }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_TEACHINGTIP
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TeachingTipAutomationPeer/TeachingTipAutomationPeer.cpp"
#undef WINUI_XAML_TEACHINGTIP
}

#endif
