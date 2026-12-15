// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/IsTextTrimmedChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/BlockCollection/BlockCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Overflow = Controls::RichTextBlockOverflow;
    using SourceBlock = Controls::RichTextBlock;
    using Text = Controls::TextBlock;
    using Element = Xaml::FrameworkElement;
    using Direction = Documents::LogicalDirection;
    using Point = winrt::Windows::Foundation::Point;
    using BlockList = Documents::implementation::BlockCollection;

    static void check_next(Xaml::UIElement const& owner, Overflow next)
    {
        if (next)
        {
            auto previous = get_self<RichTextBlockOverflow>(next)->previous.get();
            if (previous && previous != owner) throw hresult_illegal_method_call();
        }
        for (; next; next = next.OverflowContentTarget())
            if (next == owner) throw hresult_invalid_argument(L"Cyclic overflow chain");
    }

    static void link(Xaml::UIElement const& owner, mux::runtime::Object const& old, mux::runtime::Object const& next)
    {
        if (auto value = old.try_as<Overflow>())
        {
            auto state = get_self<RichTextBlockOverflow>(value);
            state->previous = {};
            state->connect_source(nullptr, 0, 0);
        }
        if (auto value = next.try_as<Overflow>())
            get_self<RichTextBlockOverflow>(value)->previous = owner.as<Element>();
    }

    static void configure(SourceBlock const& source, Text const& text)
    {
        text.FontSize(source.FontSize());
        text.FontFamily(source.FontFamily());
        text.FontWeight(source.FontWeight());
        text.FontStyle(source.FontStyle());
        text.FontStretch(source.FontStretch());
        text.Foreground(source.Foreground());
        text.TextWrapping(source.TextWrapping());
        text.TextTrimming(source.TextTrimming());
        text.TextAlignment(source.TextAlignment());
        text.HorizontalTextAlignment(source.HorizontalTextAlignment());
        text.LineHeight(source.LineHeight());
        text.LineStackingStrategy(source.LineStackingStrategy());
        text.CharacterSpacing(source.CharacterSpacing());
        text.IsTextSelectionEnabled(source.IsTextSelectionEnabled());
        text.SelectionHighlightColor(source.SelectionHighlightColor());
        text.TextLineBounds(source.TextLineBounds());
        text.OpticalMarginAlignment(source.OpticalMarginAlignment());
        text.IsColorFontEnabled(source.IsColorFontEnabled());
        text.TextReadingOrder(source.TextReadingOrder());
        text.IsTextScaleFactorEnabled(source.IsTextScaleFactorEnabled());
        text.TextDecorations(source.TextDecorations());
        text.SelectionFlyout(source.SelectionFlyout());
    }

    template<class D, class T>
    static void trimmed(D& block, T const& owner, bool overflow)
    {
        using Layer = Xaml::implementation::DependencyObject::Source;
        block.update(D::HasOverflowContentDescriptor, Layer::Inherited, box_value(overflow));
        bool value = overflow && !owner.OverflowContentTarget();
        if (owner.IsTextTrimmed() == value) return;
        block.update(D::IsTextTrimmedDescriptor, Layer::Inherited, box_value(value));
        using Args = Controls::IsTextTrimmedChangedEventArgs;
        auto name = std::wstring(D::IsTextTrimmedDescriptor.owner) + L".IsTextTrimmedChanged";
        block.template raise<winrt::Windows::Foundation::TypedEventHandler<T, Args>>(
            name, owner, make<IsTextTrimmedChangedEventArgs>());
    }

    Documents::BlockCollection RichTextBlock::Blocks()
    {
        if (!blocks.get())
        {
            auto list = make_self<BlockList>();
            list->attach(self());
            blocks.set(list.as<Documents::BlockCollection>());
        }
        return blocks.get();
    }

    Text RichTextBlock::presenter()
    {
        if (!body.get())
        {
            Text text;
            body.set(text);
            auto view = get_self<TextBlock>(text);
            view->owner = self().as<Element>();
            view->display({});
            adopt(text);
            text.SelectionChanged([weak = get_weak()](auto const& sender, auto const&)
            {
                if (auto block = weak.get())
                {
                    auto value = sender.template as<Text>().SelectedText();
                    block->update(SelectedTextDescriptor, Source::Inherited, box_value(value));
                    auto args = make_self<Xaml::implementation::RoutedEventArgs>();
                    args->original.set(block->self());
                    block->raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.RichTextBlock.SelectionChanged",
                        block->self(), args.as<Xaml::RoutedEventArgs>());
                }
            });
        }
        return body.get();
    }

    void RichTextBlock::refresh_text()
    {
        mux::runtime::TextContent value;
        bool first = true;
        for (auto const& block : Blocks())
        {
            if (!first) value.append(L"\r\n");
            value.append(block);
            first = false;
        }
        get_self<TextBlock>(presenter())->display(std::move(value));
        ++revision;
        InvalidateMeasure();
    }

    void RichTextBlock::changed(Property const& key)
    {
        if (&key == &HasOverflowContentDescriptor || &key == &IsTextTrimmedDescriptor || &key == &SelectedTextDescriptor) return;
        ++revision;
        FrameworkElement::changed(key);
    }

    void RichTextBlock::replacing(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &OverflowContentTargetDescriptor) check_next(self(), next.try_as<Overflow>());
        FrameworkElement::replacing(key, old, next);
    }

    void RichTextBlock::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key != &OverflowContentTargetDescriptor) return;
        link(self(), old, next);
        if (auto target = OverflowContentTarget())
            get_self<RichTextBlockOverflow>(target)->connect_source(self().as<SourceBlock>(), visible, revision);
    }

    RichTextBlock::Visuals RichTextBlock::children()
    {
        if (auto child = body.get()) return { child };
        return {};
    }

    RichTextBlock::Size RichTextBlock::MeasureOverride(Size const& size)
    {
        auto text = presenter();
        configure(self().as<SourceBlock>(), text);
        text.Padding(Padding());
        text.MaxLines(MaxLines());
        text.Measure(size);
        return text.DesiredSize();
    }

    RichTextBlock::Size RichTextBlock::ArrangeOverride(Size const& size)
    {
        auto text = presenter();
        text.Arrange({ 0, 0, size.Width, size.Height });
        visible = get_self<TextBlock>(text)->visible;
        auto source = self().as<SourceBlock>();
        trimmed(*this, source, visible < text.Text().size() || text.IsTextTrimmed());
        if (auto target = OverflowContentTarget())
            get_self<RichTextBlockOverflow>(target)->connect_source(source, visible, revision);
        return size;
    }

    RichTextBlock::Position RichTextBlock::GetPositionFromPoint(Point const& point)
    {
        return get_self<TextBlock>(presenter())->hit_text(point);
    }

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

    static Documents::TextPointer at(SourceBlock const& owner, uint32_t position, Direction direction)
    {
        if (!owner) return nullptr;
        auto view = get_self<RichTextBlock>(owner)->presenter();
        auto text = get_self<TextBlock>(view);
        return text->pointer(text->content().position(position), direction);
    }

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
}
