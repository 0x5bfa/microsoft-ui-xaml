// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "SecondaryContentRelationship.h"

namespace winrt::Microsoft::UI::Xaml::Internal::implementation
{
    using Link = SecondaryContentRelationship;

    com_ptr<Link> Link::create(Xaml::UIElement const& source, Xaml::UIElement const& owner,
        Holder const& transform, bool horizontal)
    {
        if (!source || !owner || !transform) throw hresult_invalid_argument();
        auto link = make_self<Link>();
        link->viewer = source.as<Viewer>();
        link->target = owner;
        link->main = transform;
        link->horizontal = horizontal;
        return link;
    }

    Link::Relation Link::CreateStickyHeaderRelationship(Xaml::UIElement const& source, Xaml::UIElement const& panel,
        Holder const& transform, Holder const& header, double top, double bottom, double height)
    {
        auto link = create(source, panel, transform, false);
        auto end = std::max(top, bottom - height);
        link->input = { std::min(0., top - 1), top, end };
        link->output = { 0, 0, top - end };
        link->auxiliary = header;
        return link.as<Relation>();
    }

    Link::Relation Link::CreateClipTransformRelationship(Xaml::UIElement const& source, Xaml::UIElement const& owner,
        Holder const& transform, double extent, double viewport)
    {
        auto link = create(source, owner, transform, false);
        auto end = std::max(0., extent - viewport);
        link->input = { 0, end };
        link->output = { 0, -end };
        return link.as<Relation>();
    }

    Link::Relation Link::CreateParallaxRelationship(Xaml::UIElement const& source, Xaml::UIElement const& owner,
        Holder const& transform, Offsets primary, Offsets secondary)
    {
        if (primary.size() != secondary.size() || primary.size() < 2 ||
            !std::is_sorted(primary.begin(), primary.end())) throw hresult_invalid_argument();
        auto link = create(source, owner, transform, true);
        link->input.assign(primary.begin(), primary.end());
        link->output.assign(secondary.begin(), secondary.end());
        return link.as<Relation>();
    }

    Link::Relation Link::CreateStaticElementRelationship(Xaml::UIElement const& source, Xaml::UIElement const& owner,
        Holder const& transform, bool horizontal, bool inverted)
    {
        auto link = create(source, owner, transform, horizontal);
        link->slope = inverted ? 1 : -1;
        return link.as<Relation>();
    }

    double Link::evaluate(double offset) const
    {
        if (input.empty()) return slope * offset;
        // Repeated offsets form a step. The rightmost value at the step wins.
        auto upper = std::upper_bound(input.begin(), input.end(), offset);
        if (upper == input.begin()) return output.front();
        if (upper == input.end()) return output.back();
        size_t i = upper - input.begin();
        double t = (offset - input[i - 1]) / (input[i] - input[i - 1]);
        return std::lerp(output[i - 1], output[i], t);
    }

    void Link::write(Holder const& value, double translation)
    {
        if (!value) return;
        auto x = horizontal ? translation : 0.;
        auto y = horizontal ? 0. : translation;
        if (auto transform = value.try_as<Media::CompositeTransform>())
        {
            transform.TranslateX(x);
            transform.TranslateY(y);
        }
        else
        {
            auto shift = value.as<Media::TranslateTransform>();
            shift.X(x);
            shift.Y(y);
        }
    }

    void Link::SetAuxiliaryDependencyPropertyHolder(Holder const& value)
    {
        tracking.check_thread();
        auxiliary = value;
        if (subscription) UpdateDependencyProperties();
    }

    void Link::UpdateDependencyProperties()
    {
        tracking.check_thread();
        auto source = viewer.get();
        if (!source || !target.get()) return;
        // Direct Manipulation uses the opposite sign from XAML transform properties.
        auto translation = -evaluate(horizontal ? source.HorizontalOffset() : source.VerticalOffset());
        write(main.get(), translation);
        write(auxiliary.get(), translation);
    }

    Xaml::DependencyProperty Link::offset_property() const
    {
        return horizontal ? Viewer::HorizontalOffsetProperty() : Viewer::VerticalOffsetProperty();
    }

    void Link::Apply()
    {
        tracking.check_thread();
        auto source = viewer.get();
        if (!source || !target.get()) throw hresult_error(RO_E_CLOSED);
        if (!subscription)
        {
            auto token = source.RegisterPropertyChangedCallback(offset_property(), [weak = get_weak()](auto&&, auto&&)
            {
                if (auto link = weak.get()) link->UpdateDependencyProperties();
            });
            subscription = token;
            try { active.set(source); }
            catch (...) { subscription.reset(); source.UnregisterPropertyChangedCallback(offset_property(), token); throw; }
        }
        try { UpdateDependencyProperties(); }
        catch (...) { Remove(); throw; }
    }

    void Link::Remove()
    {
        tracking.check_thread();
        if (auto token = std::exchange(subscription, std::nullopt))
        {
            if (auto source = active.get()) source.UnregisterPropertyChangedCallback(offset_property(), *token);
            active.set(nullptr);
        }
    }

    Link::~SecondaryContentRelationship()
    {
        if (subscription)
            try { if (auto source = viewer.get()) source.UnregisterPropertyChangedCallback(offset_property(), *subscription); }
            catch (...) {}
    }

    void SecondaryContentRelationship::PrepareForCurveUpdate() { Remove(); }
}
