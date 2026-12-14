// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SemanticZoom.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SemanticZoom : generated::SemanticZoomT<SemanticZoom>
    {
        static bool DefaultIsZoomedInViewActive() { return true; }
        static bool DefaultCanChangeViews() { return true; }
        static bool DefaultIsZoomOutButtonEnabled() { return true; }
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void ToggleActiveView();
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        void OnManipulationDelta(Input::ManipulationDeltaRoutedEventArgs const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;

    private:
        void switch_views();
        bool select(bool zoomIn);
        weak_ref<Element> inside, outside;
        weak_ref<Controls::Button> zoomOut;
        Primitives::ButtonBase::Click_revoker click;
        bool pending{}, switching{};
    };
}
