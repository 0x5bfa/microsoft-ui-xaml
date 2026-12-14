// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Composition.Interactions.h>
#include "Controls.SwipeControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SwipeControl : generated::SwipeControlT<SwipeControl>
    {
        SwipeControl();
        ~SwipeControl();
        void Close();
        Visual default_content() override;
        void OnApplyTemplate() override;
        Size MeasureOverride(Size const&) override;
        void changing_root(bool) override;
        void replaced(Property const&, Object const&, Object const&) override;

        bool GetIsOpen() const { return open; }
        bool GetIsIdle() const { return idle; }
        static Controls::SwipeControl GetLastInteractedWithSwipeControl();

    private:
        enum class Side { Left, Right, Top, Bottom, None };
        using Items = Controls::SwipeItems;
        using Observable = winrt::Windows::Foundation::Collections::IObservableVector<Controls::SwipeItem>;
        using Tracker = UI::Composition::Interactions::InteractionTracker;
        using InteractionSource = UI::Composition::Interactions::VisualInteractionSource;
        struct Interaction;
        static constexpr float threshold = 100.f;
        static constexpr float closeVelocity = 31.f;
        static constexpr double epsilon = 0.0001;
        static constexpr Side sides[]{ Side::Left, Side::Right, Side::Top, Side::Bottom };
        static constexpr wchar_t const* availability[]{ L"hasLeftContent", L"hasRightContent", L"hasTopContent", L"hasBottomContent" };
        bool near_side() const { return side == Side::Left || side == Side::Top; }
        Items collection(Side);
        bool has_items(Side);
        void validate_orientation(bool initialize);
        void items_changed(Side);
        void resize();
        void initialize_tracker();
        void release_tracker() noexcept;
        void configure_resting_values();
        void update_content(Side);
        void clear_content();
        void update_colors();
        void update_offset(float);
        void update_open(bool);
        void update_idle(bool);
        void settle();
        void dismiss();
        bool remain_open();
        void attach_dismissal();
        void detach_dismissal() noexcept;
        void pressed(Input::PointerRoutedEventArgs const&);

        weak_ref<Controls::Grid> foreground, background, inputEater;
        weak_ref<Controls::StackPanel> panel;
        weak_ref<Items> current;
        Observable::VectorChanged_revoker collections[4];
        Xaml::FrameworkElement::SizeChanged_revoker panelSize;
        Xaml::UIElement::Tapped_revoker tapped;
        weak_ref<Xaml::UIElement> dismissalRoot;
        event_token outsidePress{}, keyDown{}, pointer{}, loadedToken{}, sizeToken{};
        Xaml::XamlRoot::Changed_revoker rootChanged;
        winrt::Windows::UI::Core::CoreAcceleratorKeys::AcceleratorKeyActivated_revoker accelerator;
        Tracker tracker{ nullptr };
        InteractionSource input{ nullptr };
        UI::Composition::Interactions::IInteractionTrackerOwner owner{ nullptr };
        UI::Composition::ExpressionAnimation swipe{ nullptr };
        UI::Composition::ExpressionAnimation execute{ nullptr };
        mux::runtime::tracker_ref<Media::RectangleGeometry> revealClip{ tracking };
        bool horizontal{ true }, open{}, idle{ true }, interacting{}, closing{}, opening{}, reached{};
        bool blockNear{}, blockFar{};
        Side side{ Side::None };
    };
}
