// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Media/RevealBorderLight/RevealBorderLight.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Private.Media/XamlAmbientLight/XamlAmbientLight.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    namespace
    {
        using Node = UI::Xaml::implementation::UIElement;
        using Preview = UI::Xaml::Hosting::ElementCompositionPreview;
        using Device = UI::Input::PointerDeviceType;
        using Element = UI::Xaml::UIElement;
        using Light = UI::Xaml::Media::XamlLight;

        struct RootLights
        {
            weak_ref<Element> root;
            size_t users{};
            std::vector<weak_ref<Light>> owned;
        };
        thread_local std::vector<RootLights> roots;

        Element ancestor(Element current)
        {
            while (auto parent = Node::node(current).visual_parent()) current = parent;
            return current;
        }
    }

    void RevealBorderLight::attach(Element const& element, bool connected)
    {
        auto root = ancestor(element);
        std::erase_if(roots, [](auto const& entry) { return !entry.root.get(); });
        auto entry = std::find_if(roots.begin(), roots.end(), [&](auto const& item) { return item.root.get() == root; });
        if (!connected)
        {
            if (entry == roots.end() || --entry->users) return;
            auto owned = std::move(entry->owned);
            roots.erase(entry);
            auto lights = root.Lights();
            for (auto const& weak : owned)
            {
                uint32_t index{};
                if (auto light = weak.get(); light && lights.IndexOf(light, index)) lights.RemoveAt(index);
            }
            return;
        }
        if (entry != roots.end())
        {
            ++entry->users;
            return;
        }

        auto lights = root.Lights();
        roots.push_back({ make_weak(root), 1, {} });
        for (auto const& light : lights)
            if (light.try_as<Media::RevealBorderLight>()) return;

        // The light and dark pairs have distinct IDs. Both themes may be
        // present at once under a single root through RequestedTheme.
        std::vector<XamlLightType> additions;
        for (auto target : { Theme::Light, Theme::Dark })
            for (auto isWide : { false, true })
            {
                auto item = make_self<RevealBorderLight>();
                item->theme = target;
                item->wide = isWide;
                additions.push_back(item.as<XamlLightType>());
            }
        additions.push_back(make_self<XamlAmbientLight>().as<XamlLightType>());
        for (auto const& light : additions) roots.back().owned.emplace_back(light);
        for (auto const& light : additions) lights.Append(light);
    }

    RevealBorderLight::XamlLightType RevealBorderLight::find(Theme target, bool isWide)
    {
        auto search = [&](Element const& root) -> XamlLightType
        {
            if (root)
                for (auto const& value : root.Lights())
                    if (auto light = value.try_as<Media::RevealBorderLight>())
                    {
                        auto item = get_self<RevealBorderLight>(light);
                        if (item->theme == target && item->wide == isWide) return value;
                    }
            return nullptr;
        };
        if (auto window = UI::Xaml::Window::Current())
            if (auto content = window.Content()) return search(ancestor(content));
        for (auto const& entry : roots)
            if (auto value = search(entry.root.get())) return value;
        return nullptr;
    }

    void RevealBorderLight::OnConnected(Element const&)
    {
        materials.listen([weak = get_weak()] { if (auto self = weak.get()) self->refresh(); });
        refresh();
    }

    void RevealBorderLight::OnDisconnected(Element const& element)
    {
        release(element);
        materials.reset();
    }

    void RevealBorderLight::refresh()
    {
        auto element = owner.get();
        if (!element || !materials.resources) return;
        if (materials.resources->reveal_disabled())
        {
            release(element);
            return;
        }
        if (CompositionLight()) return;

        auto compositor = Preview::GetElementVisual(element).Compositor();
        auto light = compositor.CreateSpotLight();
        light.ConstantAttenuation(1);
        light.LinearAttenuation(wide ? .5f : 3.f);
        light.InnerConeAngleInDegrees(0);
        light.OuterConeAngleInDegrees(wide ? 16.7403f : 16.94532f);
        light.InnerConeColor({ 255, 255, 255, 255 });
        light.OuterConeColor({ 255, 255, 255, 255 });
        light.InnerConeIntensity(0);
        light.OuterConeIntensity(0);
        light.IsEnabled(false);
        auto props = light.Properties();
        props.InsertScalar(L"SpotlightHeight", wide ? 256.f : 128.f);
        pointer.set(Preview::GetPointerPositionPropertySet(element));
        auto offset = compositor.CreateExpressionAnimation(L"pointer.Position + Vector3(0,0,props.SpotlightHeight)");
        offset.SetReferenceParameter(L"props", props);
        offset.SetReferenceParameter(L"pointer", pointer.get());
        light.StartAnimation(L"Offset", offset);
        CompositionLight(light);

        // Routed handlers work in desktop islands without a CoreWindow.
        auto& node = Node::node(element);
        auto listen = [&](std::wstring_view name, auto callback)
        {
            UI::Xaml::Input::PointerEventHandler handler = [weak = get_weak(), callback](auto const&, auto const& args)
            {
                if (auto self = weak.get()) callback(*self, args.Pointer().PointerDeviceType());
            };
            handlers.emplace_back(name, node.AddEvent(name, handler, true));
        };
        listen(L"Microsoft.UI.Xaml.UIElement.PointerEntered", [](auto& self, Device) { self.switch_light(true); });
        listen(L"Microsoft.UI.Xaml.UIElement.PointerPressed", [](auto& self, Device) { self.switch_light(true); });
        listen(L"Microsoft.UI.Xaml.UIElement.PointerExited", [](auto& self, Device) { self.switch_light(false); });
        listen(L"Microsoft.UI.Xaml.UIElement.PointerMoved", [](auto& self, Device device)
        {
            if (device == Device::Mouse && !self.captureLost) self.switch_light(true);
            self.captureLost = false;
        });
        listen(L"Microsoft.UI.Xaml.UIElement.PointerReleased", [](auto& self, Device device)
        {
            if (device == Device::Touch) self.switch_light(false);
        });
        listen(L"Microsoft.UI.Xaml.UIElement.PointerCaptureLost", [](auto& self, Device device)
        {
            self.captureLost = device == Device::Touch || device == Device::Pen;
            self.switch_light(false);
        });
    }

    void RevealBorderLight::switch_light(bool value)
    {
        auto light = CompositionLight().try_as<UI::Composition::SpotLight>();
        if (!light || on == value) return;
        on = value;
        completion.revoke();
        if (on) light.IsEnabled(true);
        auto compositor = light.Compositor();
        auto animation = compositor.CreateScalarKeyFrameAnimation();
        animation.Duration(std::chrono::milliseconds(250));
        animation.InsertKeyFrame(1, on ? 1.f : 0.f);
        auto batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
        if (!on)
            completion = batch.Completed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto self = weak.get(); self && !self->on)
                    if (auto current = self->CompositionLight()) current.IsEnabled(false);
            });
        light.StartAnimation(L"InnerConeIntensity", animation);
        light.StartAnimation(L"OuterConeIntensity", animation);
        batch.End();
    }

    void RevealBorderLight::release(Element const& element)
    {
        for (auto const& [name, token] : handlers) Node::node(element).RemoveEvent(name, token);
        handlers.clear();
        completion.revoke();
        captureLost = on = false;
        if (auto light = CompositionLight()) light.StopAnimation(L"Offset");
        CompositionLight(nullptr);
        if (auto data = pointer.get()) data.Close();
        pointer.set(nullptr);
    }

    hstring RevealBorderLight::id(Theme theme)
    {
        return theme == Theme::Light ? L"Microsoft.UI.Xaml.Media.RevealBorderLight_LightTheme" :
            L"Microsoft.UI.Xaml.Media.RevealBorderLight_DarkTheme";
    }

    hstring RevealBorderLight::GetId() { return id(theme); }
}
