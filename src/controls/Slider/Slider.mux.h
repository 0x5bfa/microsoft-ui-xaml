// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Slider.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Slider : generated::SliderT<Slider>
    {
        Slider();
        static double DefaultStepFrequency() { return 1.; }
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Horizontal; }
        static Primitives::SliderSnapsTo DefaultSnapsTo() { return Primitives::SliderSnapsTo::StepValues; }
        static Primitives::TickPlacement DefaultTickPlacement() { return Primitives::TickPlacement::Inline; }
        static bool DefaultIsThumbToolTipEnabled() { return true; }
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPreviewKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerMoved(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void changing_root(bool live) override;
        void local_write(Property const&, bool) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool transitions) override;
        double thumb_length();

    private:
        struct Track
        {
            weak_ref<Controls::Grid> grid;
            weak_ref<Primitives::Thumb> thumb;
            weak_ref<Element> decrease;
            weak_ref<Controls::ToolTip> tip;
            bool defaultTip{};
            Primitives::Thumb::DragStarted_revoker started;
            Primitives::Thumb::DragDelta_revoker delta;
            Primitives::Thumb::DragCompleted_revoker completed;
            Element::SizeChanged_revoker resized, thumbResized;
        };
        Track m_horizontal, m_vertical;
        bool vertical() { return Orientation() == Controls::Orientation::Vertical; }
        Track& track() { return vertical() ? m_vertical : m_horizontal; }
        bool reversed();
        double length();
        void attach(Track&, bool);
        void update_track();
        void update_tip();
        void step(bool);
        double closest(double step, double value);
        void move(double);
        void move_to(Input::PointerRoutedEventArgs const&);
        void finish();
        void constrain(Property const* changing = nullptr, Object const& old = nullptr);
        Object m_previousValue{ nullptr }, m_previousMaximum{ nullptr };
        std::optional<uint32_t> m_pointer;
        std::optional<double> m_preEngagement;
        bool m_over{}, m_dragging{}, m_processing{}, m_disengagedWithA{}, m_constraining{};
        double m_dragValue{};
    };
}
