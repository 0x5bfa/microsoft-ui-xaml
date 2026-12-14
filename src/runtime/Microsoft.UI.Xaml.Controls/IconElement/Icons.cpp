// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIconSource/AnimatedIconSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/FontIcon/FontIcon.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/IconSourceElement/IconSourceElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ImageIcon/ImageIcon.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ImageIconSource/ImageIconSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SymbolIcon/SymbolIcon.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SymbolIconSource/SymbolIconSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    void IconElement::set_child(Xaml::FrameworkElement const& next)
    {
        if (child.get() == next) return;
        if (next) validate_child(next);
        if (auto old = child.get()) orphan(old);
        child.set(next);
        if (next) adopt(next);
    }

    Controls::TextBlock IconElement::glyph()
    {
        auto value = child.get().try_as<Controls::TextBlock>();
        if (!value)
        {
            value = Controls::TextBlock();
            value.VerticalAlignment(Xaml::VerticalAlignment::Center);
            value.TextAlignment(Xaml::TextAlignment::Center);
            set_child(value);
        }
        if (auto brush = Foreground()) value.Foreground(brush);
        else value.ClearValue(Controls::TextBlock::ForegroundProperty());
        return value;
    }

    void FontIcon::prepare()
    {
        IconElement::prepare();
        auto value = glyph();
        value.FontFamily(FontFamily());
        value.FontSize(FontSize());
        value.FontWeight(FontWeight());
        value.FontStyle(FontStyle());
        value.IsTextScaleFactorEnabled(IsTextScaleFactorEnabled());
        value.Text(Glyph());
    }

    void SymbolIcon::prepare()
    {
        IconElement::prepare();
        auto value = glyph();
        if (!family.get()) family.set(Media::FontFamily(L"Segoe UI Symbol"));
        value.FontFamily(family.get());
        value.FontSize(20);
        wchar_t code = wchar_t(Symbol());
        value.Text(hstring(&code, 1));
    }

    void ImageIcon::prepare()
    {
        IconElement::prepare();
        auto image = child.get().try_as<Controls::Image>();
        if (!image)
        {
            image = Controls::Image();
            set_child(image);
        }
        image.Source(Source());
    }

    void IconSourceElement::replaced(Property const& key, Object const& old, Object const& next)
    {
        IconElement::replaced(key, old, next);
        if (&key == &IconSourceDescriptor)
            set_child(next ? next.as<Controls::IconSource>().CreateIconElement() : nullptr);
        if (&key == &ForegroundDescriptor || &key == &IconSourceDescriptor)
            if (auto icon = child.get().try_as<Controls::IconElement>())
            {
                auto source = IconSource();
                icon.Foreground(Foreground() ? Foreground() : source.Foreground());
            }
    }

    SymbolIconSource::Identifier SymbolIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == SymbolProperty()) return Controls::SymbolIcon::SymbolProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }

    ImageIconSource::Identifier ImageIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == ImageSourceProperty()) return Controls::ImageIcon::SourceProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }

    AnimatedIconSource::Identifier AnimatedIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == SourceProperty()) return Controls::AnimatedIcon::SourceProperty();
        if (key == FallbackIconSourceProperty()) return Controls::AnimatedIcon::FallbackIconSourceProperty();
        if (key == MirroredWhenRightToLeftProperty()) return Controls::AnimatedIcon::MirroredWhenRightToLeftProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }
}
