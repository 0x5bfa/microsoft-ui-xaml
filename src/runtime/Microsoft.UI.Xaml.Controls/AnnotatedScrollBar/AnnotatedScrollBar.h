// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ScrollView/ScrollController.h"
#include "Controls.AnnotatedScrollBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnnotatedScrollBar : ScrollControllerBase<AnnotatedScrollBar,
        implements<AnnotatedScrollBar, cloaked<Primitives::IScrollController>,
            cloaked<Primitives::IScrollControllerPanningInfo>, generated::AnnotatedScrollBarT<AnnotatedScrollBar>, no_module_lock>>
    {
        using Kind = AnnotatedScrollBarScrollingEventKind;
        using Label = Controls::AnnotatedScrollBarLabel;
        using Collection = winrt::Windows::Foundation::Collections::IObservableVector<Label>;
        using Panning = Primitives::IScrollControllerPanningInfo;
        using PanArgs = Primitives::ScrollControllerPanRequestedEventArgs;
        using PointerArgs = Input::PointerRoutedEventArgs;

        AnnotatedScrollBar();
        weak_ref<AnnotatedScrollBar> get_weak() { return public_weak<AnnotatedScrollBar>(); }
        hstring GetRuntimeClassName() const override { return L"Microsoft.UI.Xaml.Controls.AnnotatedScrollBar"; }
        Controller ScrollController() { return get_strong().as<Controller>(); }
        bool controller_enabled() { return IsEnabled(); }
        void refresh_position();
        Panning PanningInfo() { return get_strong().as<Panning>(); }
        bool IsRailEnabled() { return true; }
        Controls::Orientation PanOrientation() { return Controls::Orientation::Vertical; }
        Visual PanningElementAncestor() { return track.get(); }
        void SetPanningElementExpressionAnimationSources(UI::Composition::CompositionPropertySet const&,
            hstring const&, hstring const&, hstring const&, hstring const&);
        using ChangedHandler = winrt::Windows::Foundation::TypedEventHandler<Panning, Object>;
        using PanHandler = winrt::Windows::Foundation::TypedEventHandler<Panning, PanArgs>;
        event_token Changed(ChangedHandler const& handler) { return changedEvent.add(handler); }
        void Changed(event_token const& token) noexcept { changedEvent.remove(token); }
        event_token PanRequested(PanHandler const& handler) { return panEvent.add(handler); }
        void PanRequested(event_token const& token) noexcept { panEvent.remove(token); }

        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void OnPointerMoved(PointerArgs const&) override;
        void OnPointerEntered(PointerArgs const&) override;
        void OnPointerExited(PointerArgs const&) override;
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const&) override;
        void OnPointerCaptureLost(PointerArgs const&) override;
        void OnPointerCanceled(PointerArgs const&) override;

    private:
        void observe();
        void layout_labels();
        void rebuild();
        void move(double, Kind);
        void detail(double);
        void clear_detail();
        void end_drag();
        double coordinate(PointerArgs const&);
        double factor{ 1 };
        bool dirty{ true };
        std::optional<uint32_t> pointer;
        Collection::VectorChanged_revoker collectionChanged;
        Primitives::ButtonBase::Click_revoker decrement, increment;
        weak_ref<Controls::Grid> track, labelsGrid;
        weak_ref<Element> thumb, ghost;
        weak_ref<Controls::ToolTip> tip;
        weak_ref<Controls::ContentPresenter> detailPresenter;
        UI::Composition::CompositionPropertySet sources{ nullptr };
        hstring multiplier;
        event<ChangedHandler> changedEvent;
        event<PanHandler> panEvent;
        std::vector<float> heights;
    };
}
