// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SplitView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SplitView : generated::SplitViewT<SplitView>
    {
        static double DefaultOpenPaneLength() { return 320; }
        static double DefaultCompactPaneLength() { return 48; }
        SplitView();
        Object initial(Property const&) override;
        void loaded(bool live, bool deferred) override;
        void update_state(bool transitions) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        bool can_dismiss();
        bool try_dismiss();
        Visuals children() override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void refresh_lengths();
        mux::runtime::tracker_ref<Primitives::SplitViewTemplateSettings> settings{ tracking };

    private:
        bool raise_closing();
        void pane_changed(bool open);
        void finish_transition();
        bool dismissing{}, pendingTransition{};
        Xaml::VisualStateGroup::CurrentStateChanged_revoker stateChanged;
        Visual::PointerPressed_revoker outerPointer;
        uint64_t paneGeneration{};
        Xaml::XamlRoot::Changed_revoker rootChanged;
    };
}
