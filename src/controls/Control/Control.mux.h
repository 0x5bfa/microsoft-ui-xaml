// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Control.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Control : generated::ControlT<Control>
    {
        bool ApplyTemplate();
        void prepare() override { ApplyTemplate(); }
        Xaml::DependencyObject GetTemplateChild(hstring const&);
        virtual void update_state(bool) {}
        virtual Visual default_content() { return nullptr; }
        void template_child(Visual const&);
        void template_binding(Element const&, Identifier const&, Identifier const&);
        void clear_template_bindings();
        std::vector<std::pair<Identifier, int64_t>> templateTokens;
        Visuals children() override { return visual.get() ? Visuals{ visual.get() } : Visuals{}; }
        static bool DefaultIsEnabled() { return true; }
        Object initial(Property const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        bool enabled() override { return IsEnabled(); }
        void paint(Surface&, Rect const&, double) override;
        Xaml::Thickness inset() override;
        void on_key(Input::KeyRoutedEventArgs const&, bool, bool) override;
        void on_pointer(Input::PointerRoutedEventArgs const&, PointerAction) override;
        void on_focus(Xaml::RoutedEventArgs const&, bool) override;
        virtual void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerEntered(Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerExited(Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerMoved(Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerPressed(Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerReleased(Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerCanceled(Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) {}
        virtual void OnKeyDown(Input::KeyRoutedEventArgs const&) {}
        virtual void OnKeyUp(Input::KeyRoutedEventArgs const&) {}
        virtual void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) {}
        virtual void OnPreviewKeyUp(Input::KeyRoutedEventArgs const&) {}
        virtual void OnGotFocus(Xaml::RoutedEventArgs const&) {}
        virtual void OnLostFocus(Xaml::RoutedEventArgs const&) {}
        void on_tapped(Input::TappedRoutedEventArgs const& e) override { overridable().OnTapped(e); }
        virtual void OnTapped(Input::TappedRoutedEventArgs const&) {}
        bool applied{};
        mux::runtime::tracker_ref<Visual> visual{ tracking };
    };
}
