// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/AnimatedIcon/AnimatedIcon.mux.h"
#include "controls/FontIconSource/FontIconSource.mux.h"
#include "controls/IconElement/IconElement.mux.h"
#include "controls/IconSource/IconSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    Controls::IconElement IconSource::CreateIconElement()
    {
        auto icon = overridable().CreateIconElementCore();
        if (!icon) return nullptr;
        auto owner = get_strong().as<Controls::IconSource>();
        for (auto key : properties)
        {
            if (key->attached || !key->applies(owner)) continue;
            auto source = property(*key);
            if (auto target = overridable().GetIconElementPropertyCore(source))
                icon.SetValue(target, GetValue(source));
        }
        icons.emplace_back(icon);
        return icon;
    }

    IconSource::Identifier IconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        return key == ForegroundProperty() ? Controls::IconElement::ForegroundProperty() : nullptr;
    }

    FontIconSource::Identifier FontIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        auto& source = descriptor(key);
        if (&source == &GlyphDescriptor) return Controls::FontIcon::GlyphProperty();
        if (&source == &FontSizeDescriptor) return Controls::FontIcon::FontSizeProperty();
        if (&source == &FontFamilyDescriptor) return Controls::FontIcon::FontFamilyProperty();
        if (&source == &FontWeightDescriptor) return Controls::FontIcon::FontWeightProperty();
        if (&source == &FontStyleDescriptor) return Controls::FontIcon::FontStyleProperty();
        if (&source == &IsTextScaleFactorEnabledDescriptor) return Controls::FontIcon::IsTextScaleFactorEnabledProperty();
        if (&source == &MirroredWhenRightToLeftDescriptor) return Controls::FontIcon::MirroredWhenRightToLeftProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }

    void IconSource::replaced(Property const& key, Object const&, Object const& value)
    {
        std::erase_if(icons, [](auto const& weak) { return !weak.get(); });
        if (icons.empty()) return;
        if (auto target = overridable().GetIconElementPropertyCore(property(key)))
        {
            auto snapshot = icons;
            for (auto& weak : snapshot) if (auto icon = weak.get()) icon.SetValue(target, value);
        }
    }

    void AnimatedIcon::replaced(Property const& key, Object const& old, Object const& next)
    {
        IconElement::replaced(key, old, next);
        if (&key != &FallbackIconSourceDescriptor) return;
        auto source = FallbackIconSource();
        auto icon = source ? source.CreateIconElement() : nullptr;
        if (icon) validate_child(icon);
        if (auto child = fallback.get()) orphan(child);
        fallback.set(icon);
        if (icon) adopt(icon);
    }
}
