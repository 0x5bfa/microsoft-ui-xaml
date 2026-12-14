// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsPresenter : generated::ItemsPresenterT<ItemsPresenter>
    {
        using Axis = Controls::Orientation;
        using Alignment = Primitives::SnapPointsAlignment;
        using Points = winrt::Windows::Foundation::Collections::IVectorView<float>;
        void attach(Controls::Panel const&);
        Visuals children() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        bool AreHorizontalSnapPointsRegular() { return regular(Axis::Horizontal); }
        bool AreVerticalSnapPointsRegular() { return regular(Axis::Vertical); }
        Points GetIrregularSnapPoints(Axis, Alignment);
        float GetRegularSnapPoints(Axis, Alignment, float& offset);
        Axis orientation();
    private:
        void prepare_panel();
        struct Metrics
        {
            float leading{}, header{}, panel{}, footer{}, trailing{};
            bool operator==(Metrics const&) const = default;
        };
        Metrics metrics(Axis);
        bool regular(Axis);
        void notify(Axis);
        std::optional<Metrics> horizontal, vertical;
        mux::runtime::tracker_ref<Controls::ContentControl> first{ tracking }, last{ tracking };
        mux::runtime::tracker_ref<Controls::Panel> panel{ tracking };
        weak_ref<Controls::ItemsPanelTemplate> blueprint;
        bool initialized{};
        event_token horizontalToken{}, verticalToken{};
    };
}
