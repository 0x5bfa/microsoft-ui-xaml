// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RatingControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RatingControl : generated::RatingControlT<RatingControl>
    {
        RatingControl();
        static int32_t DefaultInitialSetValue() { return 1; }
        static bool DefaultIsClearEnabled() { return true; }
        static int32_t DefaultMaxRating() { return 5; }
        static double DefaultValue() { return -1; }
        static double DefaultPlaceholderValue() { return -1; }

        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPreviewKeyUp(Input::KeyRoutedEventArgs const&) override;

    private:
        enum class State { Unset, Set, Placeholder, PointerOverSet, PointerOverPlaceholder, Disabled };
        using Panel = Controls::StackPanel;
        using PointerArgs = Input::PointerRoutedEventArgs;
        void Disconnect();
        void StampOutRatingItems();
        void Populate(Panel const&, State);
        void Customize(Visual const&, State);
        hstring Glyph(State);
        Media::ImageSource ImageSourceFor(State);
        void ApplyScale(Visual const&, int);
        void UpdateAppearance();
        double RatingWidth();
        void ResetControlSize();
        void RaiseValueChanged();
        void SetRatingTo(double, bool pointer);
        void ChangeRatingBy(double);
        void HandlePointerEntered(PointerArgs const&);
        void HandlePointerMoved(PointerArgs const&);
        void HandlePointerPressed(PointerArgs const&);
        void HandlePointerReleased(PointerArgs const&);
        void HandlePointerExited(PointerArgs const&, bool canceled, bool lost);
        void Engage();
        void Disengage();
        void RestoreValue();

        weak_ref<Panel> m_background, m_foreground;
        weak_ref<Controls::TextBlock> m_caption;
        Visual::PointerEntered_revoker m_entered;
        Visual::PointerMoved_revoker m_moved;
        Visual::PointerPressed_revoker m_pressed;
        Visual::PointerReleased_revoker m_released;
        Visual::PointerExited_revoker m_exited;
        Visual::PointerCanceled_revoker m_canceled;
        Visual::PointerCaptureLost_revoker m_lost;
        Element::SizeChanged_revoker m_resized, m_captionSize;
        Controls::Control::FocusEngaged_revoker m_engaged;
        Controls::Control::FocusDisengaged_revoker m_disengaged;
        UI::Composition::CompositionPropertySet m_parameters{ nullptr };
        double m_fontSize{ 32 }, m_scaledSize{ 32 }, m_spacing{ 8 };
        double m_offset{}, m_percentage{}, m_beforeEngagement{ -1 };
        bool m_pointerOver{}, m_down{}, m_captured{}, m_discard{}, m_confirmed{}, m_defaultContent{};
    };
}
