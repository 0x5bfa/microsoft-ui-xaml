// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DOCUMENTPEERS)
    RichTextBlockOverflow::Peer RichTextBlockOverflow::OnCreateAutomationPeer()
    {
        return Automation::Peers::RichTextBlockOverflowAutomationPeer(self().as<Controls::RichTextBlockOverflow>());
    }
#elif defined(WINUI_XAML_RICHTEXTBLOCK_1)
    void RichTextBlockOverflow::connect_source(SourceBlock const& owner, uint32_t offset, uint32_t revision)
    {
        if (source.get() == owner && first == offset && version == revision) return;
        source = owner;
        first = last = offset;
        version = revision;
        dirty = true;
        if (!owner)
        {
            if (auto text = body.get()) orphan(text);
            body.set(nullptr);
        }
        if (auto next = OverflowContentTarget())
            get_self<RichTextBlockOverflow>(next)->connect_source(owner, last, version);
        InvalidateMeasure();
    }

    void RichTextBlockOverflow::replacing(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &OverflowContentTargetDescriptor) check_next(self(), next.try_as<Overflow>());
        FrameworkElement::replacing(key, old, next);
    }

    void RichTextBlockOverflow::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key != &OverflowContentTargetDescriptor) return;
        link(self(), old, next);
        if (auto target = OverflowContentTarget())
            get_self<RichTextBlockOverflow>(target)->connect_source(source.get(), last, version);
    }

    RichTextBlockOverflow::Visuals RichTextBlockOverflow::children()
    {
        if (auto child = body.get()) return { child };
        return {};
    }

    RichTextBlockOverflow::Size RichTextBlockOverflow::MeasureOverride(Size const& size)
    {
        auto owner = source.get();
        if (!owner) return {};
        auto text = body.get();
        if (!text)
        {
            text = Text();
            body.set(text);
            adopt(text);
        }
        if (dirty)
        {
            auto primary = get_self<RichTextBlock>(owner)->presenter();
            auto const& full = get_self<TextBlock>(primary)->content();
            first = std::min(first, uint32_t(full.text.size()));
            mux::runtime::TextContent rest;
            rest.append(std::wstring_view(full.text).substr(first));
            for (auto section : full.sections)
            {
                auto& range = section.range;
                uint32_t end = range.startPosition + range.length;
                if (end <= first) continue;
                range.startPosition = std::max(first, range.startPosition) - first;
                range.length = end - first - range.startPosition;
                rest.sections.push_back(section);
            }
            get_self<TextBlock>(text)->display(std::move(rest));
            dirty = false;
        }
        configure(owner, text);
        text.MaxLines(MaxLines());
        text.Padding(Padding());
        text.Measure(size);
        return text.DesiredSize();
    }

    RichTextBlockOverflow::Size RichTextBlockOverflow::ArrangeOverride(Size const& size)
    {
        auto text = body.get();
        if (!text || !source.get()) return size;
        text.Arrange({ 0, 0, size.Width, size.Height });
        auto count = get_self<TextBlock>(text)->visible;
        last = first + count;
        trimmed(*this, self().as<Overflow>(), count < text.Text().size() || text.IsTextTrimmed());
        if (auto next = OverflowContentTarget())
            get_self<RichTextBlockOverflow>(next)->connect_source(source.get(), last, version);
        return size;
    }
#elif defined(WINUI_XAML_RICHTEXTBLOCK_2)
    RichTextBlockOverflow::Position RichTextBlockOverflow::ContentStart() { return at(source.get(), first, Direction::Forward); }
    RichTextBlockOverflow::Position RichTextBlockOverflow::ContentEnd() { return at(source.get(), last, Direction::Backward); }

    RichTextBlockOverflow::Position RichTextBlockOverflow::GetPositionFromPoint(Point const& point)
    {
        auto item = body.get();
        if (!item) return nullptr;
        auto text = get_self<TextBlock>(item);
        auto position = text->hit_text(point);
        return at(source.get(), first + text->content().index(position.Offset()), position.LogicalDirection());
    }
#else
#include "Controls.RichTextBlockOverflow.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::RichTextBlock RichTextBlockOverflow::ContentSource() { return source.get(); }

    double RichTextBlockOverflow::BaselineOffset() { return body.get() ? body.get().BaselineOffset() : 0; }
}
#endif
