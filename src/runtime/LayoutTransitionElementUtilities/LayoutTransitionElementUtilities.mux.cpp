// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "LayoutTransitionElementUtilities.mux.h"
#include "runtime/UIElement/UIElement.mux.h"

namespace mux::runtime
{
    using Node = xaml::implementation::UIElement;
    using Preview = xaml::Hosting::ElementCompositionPreview;

    // Keep overlays out of the panel's child collection and normal layout.
    // The parent owns the proxy. The sampled element may outlive the layer.
    struct LayoutTransition
    {
        winrt::weak_ref<Visual> source;
        tracker_ref<Visual> proxy;
        winrt::Microsoft::UI::Composition::CompositionVisualSurface sample{ nullptr };
        winrt::Microsoft::UI::Composition::SpriteVisual sprite{ nullptr };

        LayoutTransition(Node& owner, Visual const& from, Visual const& element)
            : source(from), proxy(owner.tracking)
        {
            proxy.set(element);
        }

        void draw(Surface& surface, double alpha)
        {
            auto from = source.get();
            auto element = proxy.get();
            if (!from || !element || !element.XamlRoot() || from.XamlRoot() != element.XamlRoot() ||
                from.Visibility() != xaml::Visibility::Visible) return;
            auto size = from.RenderSize();
            if (size.Width <= 0 || size.Height <= 0) return;
            if (!sample)
            {
                auto compositor = surface.container.Compositor();
                auto visual = compositor.CreateVisualSurface();
                visual.SourceVisual(Preview::GetElementVisual(from));
                auto copy = compositor.CreateSpriteVisual();
                copy.Brush(compositor.CreateSurfaceBrush(visual));
                Preview::SetElementChildVisual(element, copy);
                sample = visual;
                sprite = copy;
            }
            sample.SourceSize({ size.Width, size.Height });
            sprite.Size({ size.Width, size.Height });
            element.Measure(size);
            element.Arrange({ 0, 0, size.Width, size.Height });
            if (Node::node(element).visual_parent()) Node::node(element).draw(surface, alpha);
        }
    };

    void CompositionState::draw_transitions(Surface& surface, double alpha)
    {
        auto snapshot = overlays;
        for (auto const& layer : snapshot) layer->draw(surface, alpha);
    }

    void CompositionState::connect_transitions(xaml::XamlRoot const& root)
    {
        auto snapshot = overlays;
        for (auto const& layer : snapshot)
            if (auto element = layer->proxy.get()) Node::node(element).connect(root);
    }

    bool CompositionState::redirected()
    {
        std::erase_if(copies, [](auto const& weak) { return weak.expired(); });
        return !copies.empty();
    }
}

namespace winrt::Microsoft::UI::Xaml::Internal::implementation
{
    using namespace mux::runtime;
    using Utilities = LayoutTransitionElementUtilities;

    static CompositionState& ensure_state(Node& element)
    {
        if (!element.compositionState)
        {
            element.compositionState = std::make_shared<CompositionState>();
            element.compositionState->visible = element.presented.has_value();
        }
        return *element.compositionState;
    }

    Xaml::UIElement Utilities::CreateLayoutTransitionElement(Xaml::UIElement const& source, Xaml::UIElement const& parent)
    {
        if (!source) throw hresult_invalid_argument();
        auto root = source.XamlRoot();
        auto target = parent;
        if (!target && root) target = root.Content();
        if (!target || (root && target.XamlRoot() && root != target.XamlRoot())) throw hresult_invalid_argument();
        for (auto item = target; item; item = Node::node(item).visual_parent())
            if (item == source) throw hresult_invalid_argument();

        Controls::Border proxy;
        proxy.IsHitTestVisible(false);
        auto& owner = Node::node(target);
        auto layer = std::make_shared<LayoutTransition>(owner, source, proxy);
        auto& overlays = ensure_state(owner).overlays;
        auto& copies = ensure_state(Node::node(source)).copies;
        copies.emplace_back(layer);
        owner.adopt(proxy);
        overlays.push_back(std::move(layer));
        return proxy;
    }

    void Utilities::DestroyLayoutTransitionElement(Xaml::UIElement const& source, Xaml::UIElement const& parent,
        Xaml::UIElement const& proxy)
    {
        if (!source || !proxy) throw hresult_invalid_argument();
        auto target = Node::node(proxy).visual_parent();
        if (!target || (parent && parent != target)) throw hresult_invalid_argument();
        auto& owner = Node::node(target);
        if (!owner.compositionState) throw hresult_invalid_argument();
        auto& overlays = owner.compositionState->overlays;
        auto removed = std::erase_if(overlays, [&](auto const& layer)
        {
            return layer->source.get() == source && layer->proxy.get() == proxy;
        });
        if (!removed) throw hresult_invalid_argument();
        Preview::SetElementChildVisual(proxy, nullptr);
        owner.orphan(proxy);
    }
}
