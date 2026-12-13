// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Internal.SecondaryContentRelationship.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Internal::implementation
{
    struct SecondaryContentRelationship : generated::SecondaryContentRelationshipT<SecondaryContentRelationship>
    {
        using Viewer = Controls::ScrollViewer;
        using Relation = Internal::SecondaryContentRelationship;
        using Holder = Xaml::DependencyObject;
        using Offsets = array_view<double const>;
        ~SecondaryContentRelationship();

        static Relation CreateStickyHeaderRelationship(Xaml::UIElement const& viewer, Xaml::UIElement const& panel,
            Holder const& transform, Holder const& header, double top, double bottom, double height);
        static Relation CreateClipTransformRelationship(Xaml::UIElement const& viewer, Xaml::UIElement const& owner,
            Holder const& transform, double extent, double viewport);
        static Relation CreateParallaxRelationship(Xaml::UIElement const& viewer, Xaml::UIElement const& owner,
            Holder const& transform, Offsets primary, Offsets secondary);
        static Relation CreateStaticElementRelationship(Xaml::UIElement const& viewer, Xaml::UIElement const& owner,
            Holder const& transform, bool horizontal, bool inverted);
        void SetAuxiliaryDependencyPropertyHolder(Holder const& value);
        void Apply();
        void PrepareForCurveUpdate() { Remove(); }
        void Remove();
        void UpdateDependencyProperties();

    private:
        static com_ptr<SecondaryContentRelationship> create(Xaml::UIElement const&, Xaml::UIElement const&, Holder const&, bool);
        double evaluate(double offset) const;
        void write(Holder const&, double);
        weak_ref<Viewer> viewer;
        weak_ref<Xaml::UIElement> target;
        weak_ref<Holder> main, auxiliary;
        mux::runtime::tracker_ref<Viewer> active{ tracking };
        std::vector<double> input, output;
        bool horizontal{};
        double slope{};
        std::optional<int64_t> subscription;
        Xaml::DependencyProperty offset_property() const;
    };
}
