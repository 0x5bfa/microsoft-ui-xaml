// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_DOCUMENTPEERS)
    RichTextBlock::Peer RichTextBlock::OnCreateAutomationPeer()
    {
        return Automation::Peers::RichTextBlockAutomationPeer(self().as<Controls::RichTextBlock>());
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/IsTextTrimmedChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Documents/BlockCollection/BlockCollection.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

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

#define WINUI_XAML_RICHTEXTBLOCK_1
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.cpp"
#undef WINUI_XAML_RICHTEXTBLOCK_1

    static Documents::TextPointer at(SourceBlock const& owner, uint32_t position, Direction direction)
    {
        if (!owner) return nullptr;
        auto view = get_self<RichTextBlock>(owner)->presenter();
        auto text = get_self<TextBlock>(view);
        return text->pointer(text->content().position(position), direction);
    }

#define WINUI_XAML_RICHTEXTBLOCK_2
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.cpp"
#undef WINUI_XAML_RICHTEXTBLOCK_2

    RichTextBlock::RichTextBlock()
    {
        // The text presenter copies these objects during layout. Keep
        // the default instances stable across successive measure passes.
        initialize(FontFamilyDescriptor, mux::runtime::box(DefaultFontFamily()));
        initialize(ForegroundDescriptor, mux::runtime::box(DefaultForeground()));
    }

    double RichTextBlock::DefaultFontSize() { return 14; }

    winrt::Windows::UI::Text::FontWeight RichTextBlock::DefaultFontWeight() { return { 400 }; }

    winrt::Windows::UI::Text::FontStretch RichTextBlock::DefaultFontStretch() { return winrt::Windows::UI::Text::FontStretch::Normal; }

    Xaml::TextWrapping RichTextBlock::DefaultTextWrapping() { return Xaml::TextWrapping::Wrap; }

    bool RichTextBlock::DefaultIsColorFontEnabled() { return true; }

    bool RichTextBlock::DefaultIsTextScaleFactorEnabled() { return true; }

    bool RichTextBlock::DefaultIsTextSelectionEnabled() { return true; }

    Media::FontFamily RichTextBlock::DefaultFontFamily() { return Media::FontFamily::XamlAutoFontFamily(); }

    Media::Brush RichTextBlock::DefaultForeground() { return Media::SolidColorBrush({ 255, 0, 0, 0 }); }

    RichTextBlock::Position RichTextBlock::ContentStart() { return presenter().ContentStart(); }

    RichTextBlock::Position RichTextBlock::ContentEnd() { return presenter().ContentEnd(); }

    RichTextBlock::Position RichTextBlock::SelectionStart() { return presenter().SelectionStart(); }

    RichTextBlock::Position RichTextBlock::SelectionEnd() { return presenter().SelectionEnd(); }

    double RichTextBlock::BaselineOffset() { return presenter().BaselineOffset(); }

    RichTextBlock::Highlights RichTextBlock::TextHighlighters() { return presenter().TextHighlighters(); }

    void RichTextBlock::SelectAll() { presenter().SelectAll(); }

    void RichTextBlock::Select(Position const& start, Position const& end) { presenter().Select(start, end); }

    void RichTextBlock::CopySelectionToClipboard() { presenter().CopySelectionToClipboard(); }
}
#endif
