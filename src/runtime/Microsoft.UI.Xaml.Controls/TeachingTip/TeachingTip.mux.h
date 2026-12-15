// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <array>
#include <tuple>
#include "Controls.TeachingTip.mux.g.h"
#include "runtime/Microsoft.UI.Private.Controls/TeachingTipTestHooks/TeachingTipTestHooks.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TeachingTip : generated::TeachingTipT<TeachingTip>
    {
        TeachingTip();
        static bool DefaultShouldConstrainToRootBounds() { return true; }
        Visual default_content() override;
        Xaml::Thickness inset() override { return {}; }
        void paint(Surface&, Rect const&, double) override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void OnContentChanged(Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void loaded(bool, bool) override;
        bool IsIdle() const noexcept { return !m_animating && !m_closing; }

    private:
        using Hooks = UI::Private::Controls::implementation::TeachingTipTestHooks;
        friend Hooks;
        void Notify(event<Hooks::Handler>& handler)
        {
            if (handler) handler(self().as<Controls::TeachingTip>(), nullptr);
        }
        void UpdateIdle();
        void UpdateShadow();
        static void UpdateElevation(Visual const&, float);
        void UpdateDefaultBrushes();
        using Mode = TeachingTipPlacementMode;
        using Hero = TeachingTipHeroContentPlacementMode;
        using Reason = TeachingTipCloseReason;
        void DisconnectTemplate();
        void UpdateButtonsState();
        void UpdateIcon();
        void UpdateText();
        void UpdatePopupProperties();
        void UpdateHero(Hero);
        void UpdateDynamicHeroContentPlacementToTop();
        void UpdateDynamicHeroContentPlacementToBottom();
        void QueueOpenChange();
        void Open();
        void RequestClose(bool force = false);
        void FinishClose();
        void ShowPopup();
        void Announce(bool opened);
        void UpdateLightDismiss();
        void LightDismiss();
        void RaiseClosed();
        void Animate(bool expanding);
        void AnimationCompleted(bool expanding, uint64_t generation);
        void OnKey(Input::KeyRoutedEventArgs const&, bool fromPopup);
        bool FocusTip(Xaml::FocusState);
        void AttachTarget();
        bool PositionPopup();
        bool PositionTargetedPopup();
        bool PositionUntargetedPopup();
        bool UpdateTail();
        void UpdateDefaultTail();
        void UpdateSizeBasedTemplateSettings();
        static void TrySetCenterPoint(Visual const& element, Vector const& center)
        {
            if (element) element.CenterPoint(center);
        }
        Mode GetFlowDirectionAdjustedPlacement(Mode const&);
        std::tuple<Mode, bool> DetermineEffectivePlacement();
        std::tuple<Mode, bool> DetermineEffectivePlacementTargeted(double, double);
        std::tuple<Mode, bool> DetermineEffectivePlacementUntargeted(double, double);
        std::tuple<Xaml::Thickness, Xaml::Thickness> DetermineSpaceAroundTarget();
        Rect GetWindowBounds();
        Rect GetScreenBounds();
        mux::runtime::tracker_ref<Hooks::Easing> m_expandEasing{ tracking }, m_contractEasing{ tracking };
        Hooks::Duration m_expandDuration{ std::chrono::milliseconds(300) };
        Hooks::Duration m_contractDuration{ std::chrono::milliseconds(200) };
        Rect m_testWindow{}, m_testScreen{};
        bool m_useTestWindow{}, m_useTestScreen{}, m_follow{}, m_returnTop{ true }, m_shadow{ true }, m_idle{ true };
        float m_contentElevation{ 32.f }, m_tailElevation{};
        static std::array<Mode, 13> GetPlacementFallbackOrder(Mode);

        mux::runtime::tracker_ref<Element> m_rootElement{ tracking };
        mux::runtime::tracker_ref<Controls::Grid> m_tailOcclusionGrid{ tracking };
        mux::runtime::tracker_ref<Controls::Grid> m_contentRootGrid{ tracking };
        mux::runtime::tracker_ref<Controls::Grid> m_nonHeroContentRootGrid{ tracking };
        mux::runtime::tracker_ref<Controls::Border> m_heroContentBorder{ tracking };
        mux::runtime::tracker_ref<Controls::Grid> m_tailEdgeBorder{ tracking };
        mux::runtime::tracker_ref<Shapes::Polygon> m_tailPolygon{ tracking };
        mux::runtime::tracker_ref<Primitives::Popup> m_popup{ tracking }, m_lightDismissPopup{ tracking };
        mux::runtime::tracker_ref<Controls::Flyout> m_flyout{ tracking };
        Controls::Button::Click_revoker m_closeClick, m_altClick, m_actionClick;
        Xaml::FrameworkElement::SizeChanged_revoker m_sizeChanged;
        Xaml::FrameworkElement::Unloaded_revoker m_targetUnloaded;
        Xaml::FrameworkElement::LayoutUpdated_revoker m_targetLayout;
        Xaml::XamlRoot::Changed_revoker m_rootChanged;
        Xaml::UIElement::PreviewKeyDown_revoker m_rootKey, m_tipKey;
        Xaml::UIElement::PointerPressed_revoker m_dismissPointer;
        Xaml::FrameworkElement::ActualThemeChanged_revoker m_themeChanged;
        Primitives::Popup::Closed_revoker m_dismissClosed, m_popupClosed;
        Primitives::FlyoutBase::Closing_revoker m_closingFlyout;
        Primitives::FlyoutBase::Closed_revoker m_closedFlyout;
        weak_ref<Visual> m_previousFocus;
        Rect m_targetBounds{};
        Mode m_placement{ Mode::Auto }, m_tail{ Mode::Auto };
        Hero m_heroPlacement{ Hero::Auto };
        Reason m_reason{ Reason::Programmatic };
        double m_horizontalOffset{}, m_verticalOffset{};
        uint64_t m_generation{};
        bool m_open{}, m_closing{}, m_animating{}, m_queued{}, m_positioning{}, m_detaching{};

        // The tail is designed as an 8x16 pixel shape, however it is actually a 10x20 shape which is partially occluded by the tip content.
        // This is done to get the border of the tip to follow the tail shape without drawing the border on the tip edge of the tail.
        double TailLongSideActualLength();
        double TailLongSideLength();
        double TailShortSideLength();
        double MinimumTipEdgeToTailEdgeMargin();
        double MinimumTipEdgeToTailCenter();

        Xaml::CornerRadius GetTeachingTipCornerRadius();
        double TopLeftCornerRadius() { return GetTeachingTipCornerRadius().TopLeft; }
        double TopRightCornerRadius() { return GetTeachingTipCornerRadius().TopRight; }

        static bool constexpr IsPlacementTop(TeachingTipPlacementMode placement) {
            return placement == TeachingTipPlacementMode::Top ||
                placement == TeachingTipPlacementMode::TopLeft ||
                placement == TeachingTipPlacementMode::TopRight;
        }
        static bool constexpr IsPlacementBottom(TeachingTipPlacementMode placement) {
            return placement == TeachingTipPlacementMode::Bottom ||
                placement == TeachingTipPlacementMode::BottomLeft ||
                placement == TeachingTipPlacementMode::BottomRight;
        }
        static bool constexpr IsPlacementLeft(TeachingTipPlacementMode placement) {
            return placement == TeachingTipPlacementMode::Left ||
                placement == TeachingTipPlacementMode::LeftTop ||
                placement == TeachingTipPlacementMode::LeftBottom;
        }
        static bool constexpr IsPlacementRight(TeachingTipPlacementMode placement) {
            return placement == TeachingTipPlacementMode::Right ||
                placement == TeachingTipPlacementMode::RightTop ||
                placement == TeachingTipPlacementMode::RightBottom;
        }

        // These values are shifted by one because this is the 1px highlight that sits adjacent to the tip border.
        inline Xaml::Thickness BottomPlacementTopRightHighlightMargin(double width, double height) { return { (width / 2) + (TailShortSideLength() - 1.0), 0, (TopRightCornerRadius() - 1.0), 0 }; }
        inline Xaml::Thickness BottomRightPlacementTopRightHighlightMargin(double width, double height) { return { MinimumTipEdgeToTailEdgeMargin() + TailLongSideLength() - 1.0, 0, (TopRightCornerRadius() - 1.0), 0 }; }
        inline Xaml::Thickness BottomLeftPlacementTopRightHighlightMargin(double width, double height) { return { width - (MinimumTipEdgeToTailEdgeMargin() + 1.0), 0, (TopRightCornerRadius() - 1.0), 0 }; }
        static inline Xaml::Thickness constexpr OtherPlacementTopRightHighlightMargin(double width, double height) { return { 0, 0, 0, 0 }; }

        inline Xaml::Thickness BottomPlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 0, (width / 2) + (TailShortSideLength() - 1.0), 0 }; }
        inline Xaml::Thickness BottomRightPlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 0, width - (MinimumTipEdgeToTailEdgeMargin() + 1.0), 0 }; }
        inline Xaml::Thickness BottomLeftPlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 0, MinimumTipEdgeToTailEdgeMargin() + TailLongSideLength() - 1.0, 0 }; }
        inline Xaml::Thickness TopEdgePlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 1, (TopRightCornerRadius() - 1.0), 0 }; }
        // Shifted by one since the tail edge's border is not accounted for automatically.
        inline Xaml::Thickness LeftEdgePlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 1.0), 1, (TopRightCornerRadius() - 2.0), 0 }; }
        inline Xaml::Thickness RightEdgePlacementTopLeftHighlightMargin(double width, double height) { return { (TopLeftCornerRadius() - 2.0), 1, (TopRightCornerRadius() - 1.0), 0 }; }

        static inline double constexpr UntargetedTipFarPlacementOffset(float farWindowCoordinateInCoreWindowSpace, double tipSize, double offset) { return farWindowCoordinateInCoreWindowSpace - (tipSize + s_untargetedTipWindowEdgeMargin + offset); }
        static inline double constexpr UntargetedTipCenterPlacementOffset(float nearWindowCoordinateInCoreWindowSpace, float farWindowCoordinateInCoreWindowSpace, double tipSize, double nearOffset, double farOffset) { return ((static_cast<double>(nearWindowCoordinateInCoreWindowSpace) + static_cast<double>(farWindowCoordinateInCoreWindowSpace)) / 2)  - (tipSize / 2) + nearOffset - farOffset; }
        static inline double constexpr UntargetedTipNearPlacementOffset(float nearWindowCoordinateInCoreWindowSpace, double offset) { return static_cast<double>(s_untargetedTipWindowEdgeMargin) + nearWindowCoordinateInCoreWindowSpace + offset; }
        static constexpr float s_untargetedTipWindowEdgeMargin = 24;
        static constexpr float s_tailOcclusionAmount = 2;
    };
}
