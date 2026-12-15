// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "TextContent.h"
#include "runtime/Microsoft.UI.Xaml.Documents/BlockCollection/BlockCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/InlineCollection/InlineCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/Paragraph/Paragraph.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/Span/Span.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/TextPointer/TextPointer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    using Target = Xaml::DependencyObject;
    using Element = Documents::TextElement;
    using Direction = Documents::LogicalDirection;

    static void invalidate_parent(Target const& owner)
    {
        if (auto element = owner.try_as<Element>()) get_self<TextElement>(element)->invalidate();
        else if (auto view = owner.try_as<Xaml::FrameworkElement>()) mux::runtime::text_changed(view);
    }

    template<class Collection>
    static void attach_children(Collection& collection, Target const& parent)
    {
        auto before = collection.owner.get();
        if (before && parent && before != parent) throw hresult_illegal_method_call();
        auto weak = make_weak(parent);
        auto validate = [weak](auto const&, auto const& next)
        {
            auto owner = weak.get();
            if (!owner) return;
            std::set<void*> visited;
            for (auto const& value : next)
            {
                if (!value || !visited.insert(get_abi(value)).second) throw hresult_invalid_argument();
                auto node = get_self<TextElement>(value.template as<Element>());
                if (auto current = node->parent.get(); current && current != owner) throw hresult_illegal_method_call();
                for (auto item = owner.try_as<Element>(); item; item = get_self<TextElement>(item)->parent.get().try_as<Element>())
                    if (item == value) throw hresult_invalid_argument(L"An inline cannot contain an ancestor");
            }
        };
        auto values = collection.snapshot();
        validate(values, values);
        auto changed = [weak](auto const& old, auto const& next)
        {
            for (auto const& value : old) get_self<TextElement>(value.template as<Element>())->parent = {};
            auto owner = weak.get();
            for (auto const& value : next) get_self<TextElement>(value.template as<Element>())->parent = owner;
            if (owner) invalidate_parent(owner);
        };
        collection.validate = validate;
        collection.changed = changed;
        collection.owner = parent;
        for (auto const& value : values) get_self<TextElement>(value.template as<Element>())->parent = parent;
    }

    void InlineCollection::attach(Target const& parent) { attach_children(*this, parent); }
    void BlockCollection::attach(Target const& parent) { attach_children(*this, parent); }

    Documents::InlineCollection Span::Inlines()
    {
        if (!inlines.get())
        {
            auto list = make_self<InlineCollection>();
            list->attach(self());
            inlines.set(list.as<Documents::InlineCollection>());
        }
        return inlines.get();
    }

    void Span::Inlines(Documents::InlineCollection const& list)
    {
        auto old = inlines.get();
        if (old == list) return;
        if (list) get_self<InlineCollection>(list)->attach(self());
        if (old) get_self<InlineCollection>(old)->attach(nullptr);
        inlines.set(list);
        invalidate();
    }

    Documents::InlineCollection Paragraph::Inlines()
    {
        if (!inlines.get())
        {
            auto list = make_self<InlineCollection>();
            list->attach(self());
            inlines.set(list.as<Documents::InlineCollection>());
        }
        return inlines.get();
    }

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
}

namespace mux::runtime
{
    using namespace winrt;
    namespace impls = docs::implementation;

    void TextContent::append(std::wstring_view value)
    {
        for (auto ch : value)
        {
            text += ch;
            offsets.push_back(uint32_t(text.size()));
        }
    }

    void TextContent::append(docs::TextElement const& element)
    {
        auto state = get_self<impls::TextElement>(element);
        state->first = end();
        auto start = uint32_t(text.size());
        offsets.push_back(start);
        auto index = sections.size();
        sections.push_back({ make_weak(element), { start, 0 } });
        if (auto run = element.try_as<docs::Run>()) append(run.Text());
        else if (element.try_as<docs::LineBreak>()) append(L"\r\n");
        else if (element.try_as<docs::InlineUIContainer>()) append(L"\xfffc");
        else if (auto span = element.try_as<docs::Span>())
        {
            for (auto const& child : span.Inlines()) append(child);
        }
        else if (auto paragraph = element.try_as<docs::Paragraph>())
        {
            for (auto const& child : paragraph.Inlines()) append(child);
        }
        sections[index].range.length = uint32_t(text.size()) - start;
        offsets.push_back(uint32_t(text.size()));
        state->last = end();
    }

    Object TextContent::find(std::wstring_view name) const
    {
        for (auto const& section : sections)
            if (auto element = section.element.get(); element && element.Name() == name) return element;
        return nullptr;
    }

    void TextContent::format(IDWriteTextLayout* layout) const
    {
        using T = docs::TextElement;
        using Decorations = winrt::Windows::UI::Text::TextDecorations;
        // Apply outer ranges first. A descendant only overrides values it supplies.
        for (auto const& section : sections)
        {
            auto part = section.element.get();
            auto range = section.range;
            if (!part || !range.length) continue;
            auto has = [&](Identifier const& id) { return part.ReadLocalValue(id) != unset_value(); };
            if (has(T::FontSizeProperty())) check_hresult(layout->SetFontSize(float(part.FontSize()), range));
            if (has(T::FontFamilyProperty()) && part.FontFamily())
                check_hresult(layout->SetFontFamilyName(part.FontFamily().Source().c_str(), range));
            if (part.try_as<docs::Bold>() || has(T::FontWeightProperty()))
                check_hresult(layout->SetFontWeight(DWRITE_FONT_WEIGHT(part.FontWeight().Weight), range));
            if (part.try_as<docs::Italic>() || has(T::FontStyleProperty()))
                check_hresult(layout->SetFontStyle(DWRITE_FONT_STYLE(part.FontStyle()), range));
            if (has(T::FontStretchProperty()))
                check_hresult(layout->SetFontStretch(DWRITE_FONT_STRETCH(part.FontStretch()), range));
            if (has(T::LanguageProperty())) check_hresult(layout->SetLocaleName(part.Language().c_str(), range));
            if (auto link = part.try_as<docs::Hyperlink>())
                check_hresult(layout->SetUnderline(link.UnderlineStyle() == docs::UnderlineStyle::Single, range));
            if (part.try_as<docs::Underline>() || has(T::TextDecorationsProperty()))
            {
                auto value = part.TextDecorations();
                check_hresult(layout->SetUnderline((value & Decorations::Underline) == Decorations::Underline, range));
                check_hresult(layout->SetStrikethrough((value & Decorations::Strikethrough) == Decorations::Strikethrough, range));
            }
            if (has(T::CharacterSpacingProperty()))
            {
                com_ptr<IDWriteTextLayout1> extended;
                check_hresult(layout->QueryInterface(extended.put()));
                check_hresult(extended->SetCharacterSpacing(0, float(part.CharacterSpacing() * part.FontSize() / 1000), 0, range));
            }
        }
    }
}
