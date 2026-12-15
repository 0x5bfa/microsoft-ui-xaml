// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include <winrt/Microsoft.UI.Private.Media.h>
#include "runtime/Microsoft.UI.Xaml.Media/XamlLight/XamlLight.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/Brush/Brush.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/XamlCompositionBrushBase/XamlCompositionBrushBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/RevealBrush/RevealBrush.mux.h"
#include "runtime/Microsoft.UI.Private.Media/RevealHoverLight/RevealHoverLight.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    using Node = Xaml::implementation::UIElement;

    void XamlLight::AddTargetElement(hstring const& id, Element const& element)
    {
        if (!element || id.empty()) throw hresult_invalid_argument();
        if (Node::node(element).lightTargets.insert(id).second) element.InvalidateArrange();
    }

    void XamlLight::RemoveTargetElement(hstring const& id, Element const& element)
    {
        if (!element || id.empty()) throw hresult_invalid_argument();
        if (Node::node(element).lightTargets.erase(id)) element.InvalidateArrange();
    }

    void XamlLight::AddTargetBrush(hstring const& id, Media::Brush const& brush)
    {
        if (!brush || id.empty()) throw hresult_invalid_argument();
        auto impl = get_self<Brush>(brush);
        if (impl->lightTargets.insert(id).second) impl->invalidated(false);
    }

    void XamlLight::RemoveTargetBrush(hstring const& id, Media::Brush const& brush)
    {
        if (!brush || id.empty()) throw hresult_invalid_argument();
        auto impl = get_self<Brush>(brush);
        if (impl->lightTargets.erase(id)) impl->invalidated(false);
    }

    void XamlLight::CompositionLight(Light const& value)
    {
        if (source.get() == value) return;
        begin_frame();
        source.set(value);
        if (auto element = owner.get()) element.InvalidateArrange();
    }

    void XamlLight::connect(Element const& element, bool connected)
    {
        if (connected)
        {
            if (auto previous = owner.get())
            {
                if (previous == element) return;
                throw hresult_illegal_method_call();
            }
            owner = element;
            overridable().OnConnected(element);
        }
        else if (owner.get() == element)
        {
            begin_frame();
            owner = weak_ref<Element>{};
            overridable().OnDisconnected(element);
        }
    }

    void XamlLight::begin_frame()
    {
        if (auto light = source.get())
            for (auto const& visual : targets) light.Targets().Remove(visual);
        targets.clear();
    }

    void XamlLight::target(Element const& element)
    {
        auto light = source.get();
        if (!light) return;
        auto id = overridable().GetId();
        auto& node = Node::node(element);
        auto selected_by = [&](Xaml::DependencyObject const& target)
        {
            return id == L"Microsoft.UI.Xaml.Media.XamlAmbientLight" &&
                UI::Private::Media::XamlAmbientLight::GetIsTarget(target);
        };
        bool selected = node.lightTargets.contains(id) || selected_by(element);
        if (!selected)
            for (auto const& entry : node.brushes)
            {
                auto brush = element.GetValue(mux::runtime::property(*entry.first)).try_as<Media::Brush>();
                if (brush && (get_self<Brush>(brush)->lightTargets.contains(id) || selected_by(brush)))
                {
                    selected = true;
                    break;
                }
            }
        if (!selected) return;
        auto visual = node.GetVisualInternal();
        light.Targets().Add(visual);
        targets.push_back(visual);
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using LightImpl = Media::implementation::XamlLight;

    UIElement::Object UIElement::initial(Property const& key)
    {
        if (&key == &Media::implementation::RevealBrush::StateDescriptor)
        {
            // Install the observer once on first access, including a direct
            // SetValue by the visual state system. Keep the local value unset.
            auto value = DependencyObject::initial(key);
            initialize(key, value);
            RegisterPropertyChangedCallback(mux::runtime::property(key),
                [](Xaml::DependencyObject const& sender, Xaml::DependencyProperty const&)
                {
                    UI::Private::Media::implementation::RevealHoverLight::state_changed(sender.as<Xaml::UIElement>());
                });
            return value;
        }
        if (&key != &LightsDescriptor) return DependencyObject::initial(key);
        if (!lightList)
        {
            auto list = make_self<mux::runtime::ObjectVector<Media::XamlLight>>();
            list->validate = [](auto const&, auto const& next)
            {
                std::set<Media::XamlLight> unique;
                for (auto const& light : next)
                    if (!light || !unique.insert(light).second) throw hresult_invalid_argument();
            };
            list->changed = [weak = get_weak()](auto const& previous, auto const& next)
            {
                auto item = weak.get();
                if (!item || !item->XamlRoot()) return;
                auto element = item->self();
                for (auto const& light : previous)
                    if (std::find(next.begin(), next.end(), light) == next.end())
                        get_self<LightImpl>(light)->connect(element, false);
                for (auto const& light : next)
                    if (std::find(previous.begin(), previous.end(), light) == previous.end())
                        get_self<LightImpl>(light)->connect(element, true);
                item->InvalidateArrange();
            };
            lightList = std::make_unique<mux::runtime::tracker_ref<LightVector>>(tracking);
            lightList->set(list.as<LightVector>());
        }
        return lightList->get();
    }

    static void connect_brushes(UIElement& node, bool connected)
    {
        if (node.brushes.empty()) return;
        auto element = node.self();
        // A custom OnConnected can replace a different property. Snapshot
        // just the composition brushes and check each value before calling out.
        using Brush = Media::XamlCompositionBrushBase;
        std::vector<std::pair<mux::runtime::Property const*, Brush>> pending;
        for (auto const& [key, subscription] : node.brushes)
            if (auto brush = node.GetValue(mux::runtime::property(*key)).try_as<Brush>())
                pending.emplace_back(key, brush);
        for (auto const& [key, brush] : pending)
            if (!connected || (node.XamlRoot() && node.GetValue(mux::runtime::property(*key)) == brush))
                get_self<Media::implementation::XamlCompositionBrushBase>(brush)->connect(element, *key, connected);
    }

    void UIElement::connect_lights(bool connected)
    {
        connect_brushes(*this, connected);
        if (lightList)
            for (auto const& light : lightList->get().GetView()) get_self<LightImpl>(light)->connect(self(), connected);
    }

    void UIElement::apply_lights()
    {
        // Styles, templates and direct assignments can introduce brushes
        // after the element was first connected to the island.
        connect_brushes(*this, true);
        if (lightList)
            for (auto const& light : lightList->get().GetView()) get_self<LightImpl>(light)->begin_frame();
        if (lightTargets.empty() && brushes.empty()) return;
        for (auto parent = self(); parent; parent = node(parent).visual_parent())
            if (auto const& list = node(parent).lightList)
                for (auto const& light : list->get().GetView()) get_self<LightImpl>(light)->target(self());
    }
}
