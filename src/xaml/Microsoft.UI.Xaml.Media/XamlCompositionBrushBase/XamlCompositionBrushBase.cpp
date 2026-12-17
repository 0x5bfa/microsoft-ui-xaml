// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/XamlCompositionBrushBase/XamlCompositionBrushBase.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    void XamlCompositionBrushBase::connect(Xaml::UIElement const& element, Property const& property, bool connected)
    {
        auto key = std::make_pair(get_abi(element), &property);
        auto found = uses.find(key);
        if (!connected)
        {
            if (found == uses.end()) return;
            element.UnregisterPropertyChangedCallback(mux::runtime::property(property), found->second.token);
            uses.erase(found);
            connection_changed(element, false);
            if (uses.empty()) overridable().OnDisconnected();
            return;
        }

        if (found != uses.end() && found->second.element.get() == element) return;
        std::erase_if(uses, [](auto const& entry) { return !entry.second.element.get(); });
        auto dp = mux::runtime::property(property);
        auto token = element.RegisterPropertyChangedCallback(dp, [weak = get_weak()](
            Xaml::DependencyObject const& sender, Xaml::DependencyProperty const& id)
        {
            auto self = weak.get();
            if (!self) return;
            auto target = sender.as<Xaml::UIElement>();
            auto& descriptor = mux::runtime::descriptor(id);
            auto next = target.GetValue(id).try_as<Media::XamlCompositionBrushBase>();
            if (next && get_self<XamlCompositionBrushBase>(next) == self.get()) return;
            self->connect(target, descriptor, false);
            if (next && target.XamlRoot() && target.GetValue(id) == next)
                get_self<XamlCompositionBrushBase>(next)->connect(target, descriptor, true);
        });

        uses.emplace(key, Usage{ make_weak(element), token });
        try
        {
            connection_changed(element, true);
            if (uses.size() == 1) overridable().OnConnected();
        }
        catch (...)
        {
            if (uses.erase(key))
            {
                element.UnregisterPropertyChangedCallback(dp, token);
                connection_changed(element, false);
            }
            throw;
        }
    }

    UI::Composition::CompositionBrush XamlCompositionBrushBase::CompositionBrush() { return brush.get(); }

    void XamlCompositionBrushBase::CompositionBrush(UI::Composition::CompositionBrush const& value)
    {
        if (value == brush.get()) return;
        brush.set(value);
        invalidated(false);
    }

    void XamlCompositionBrushBase::OnConnected() {}

    void XamlCompositionBrushBase::OnDisconnected() {}

    void XamlCompositionBrushBase::connection_changed(Xaml::UIElement const&, bool) {}
}
