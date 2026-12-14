// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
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
}
