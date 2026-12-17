// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include <winrt/Microsoft.UI.Private.Media.h>
#include "xaml/Microsoft.UI.Xaml.Media/XamlLight/XamlLight.h"
#include "xaml/Microsoft.UI.Xaml.Media/Brush/Brush.h"
#include "xaml/Microsoft.UI.Xaml.Media/XamlCompositionBrushBase/XamlCompositionBrushBase.h"
#include "xaml/Microsoft.UI.Xaml.Media/RevealBrush/RevealBrush.h"
#include "xaml/Microsoft.UI.Private.Media/RevealHoverLight/RevealHoverLight.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"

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

    XamlLight::Light XamlLight::CompositionLight() { return source.get(); }

    hstring XamlLight::GetId() { return {}; }

    void XamlLight::OnConnected(Element const&) {}

    void XamlLight::OnDisconnected(Element const&) {}
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using LightImpl = Media::implementation::XamlLight;

#define WINUI_XAML_FROM_XAMLLIGHT_1
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_XAMLLIGHT_1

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

#define WINUI_XAML_FROM_XAMLLIGHT_2
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_XAMLLIGHT_2
}
