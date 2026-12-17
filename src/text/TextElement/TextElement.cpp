// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TEXTCONTENT)
    Xaml::FrameworkElement TextElement::host()
    {
        auto value = parent.get();
        while (auto ancestor = value.try_as<Element>()) value = get_self<TextElement>(ancestor)->parent.get();
        return value.try_as<Xaml::FrameworkElement>();
    }

    void TextElement::invalidate() { invalidate_parent(parent.get()); }

    Xaml::XamlRoot TextElement::XamlRoot()
    {
        auto owner = host();
        return owner ? owner.XamlRoot() : root.get();
    }

    TextElement::Object TextElement::FindName(hstring const& key)
    {
        if (auto owner = host()) return owner.FindName(key);
        return name == key ? self() : nullptr;
    }

    TextElement::Pointer TextElement::ElementStart() { return make<TextPointer>(self(), host(), first, Direction::Forward); }
    TextElement::Pointer TextElement::ContentStart() { return make<TextPointer>(self(), host(), first + 1, Direction::Forward); }
    TextElement::Pointer TextElement::ContentEnd() { return make<TextPointer>(self(), host(), std::max(first + 1, last - 1), Direction::Backward); }
    TextElement::Pointer TextElement::ElementEnd() { return make<TextPointer>(self(), host(), last, Direction::Backward); }
#else
#include "Documents.TextElement.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    hstring TextElement::Name() { return name; }

    void TextElement::XamlRoot(Xaml::XamlRoot const& value) { root = value; }

    void TextElement::OnDisconnectVisualChildren() {}

    double TextElement::DefaultFontSize() { return 14; }

    winrt::Windows::UI::Text::FontWeight TextElement::DefaultFontWeight() { return { 400 }; }

    bool TextElement::DefaultAllowFocusOnInteraction() { return true; }

    bool TextElement::DefaultIsTextScaleFactorEnabled() { return true; }

    void TextElement::changed(Property const&) { invalidate(); }

    TextElement::Target TextElement::self() { return get_strong().as<Target>(); }

    winrt::Windows::UI::Text::FontStretch TextElement::DefaultFontStretch() { return winrt::Windows::UI::Text::FontStretch::Normal; }
}
#endif
