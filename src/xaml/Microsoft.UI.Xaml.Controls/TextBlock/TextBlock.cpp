// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_DOCUMENTPEERS)
    TextBlock::Peer TextBlock::OnCreateAutomationPeer()
    {
        return Automation::Peers::TextBlockAutomationPeer(self().as<Controls::TextBlock>());
    }
#elif defined(WINUI_XAML_FROM_TEXTSELECTION)
    Documents::InlineCollection TextBlock::Inlines()
    {
        if (!inlines.get())
        {
            auto list = make_self<Collection>();
            auto text = Text();
            if (!text.empty())
            {
                Documents::Run run;
                run.Text(text);
                list->Append(run);
            }
            list->attach(self());
            inlines.set(list.as<Documents::InlineCollection>());
            refresh_text();
        }
        return inlines.get();
    }

    void TextBlock::refresh_text()
    {
        if (synchronizing) return;
        mux::runtime::TextContent next;
        for (auto const& item : Inlines()) next.append(item);
        display(std::move(next));
    }

    void TextBlock::display(mux::runtime::TextContent&& next)
    {
        auto value = hstring(next.text);
        document = std::move(next);
        layout = nullptr;
        if (Text() != value)
        {
            synchronizing = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ synchronizing };
            update(TextDescriptor, Source::Local, box_value(value));
        }
        else InvalidateMeasure();
    }

    mux::runtime::TextContent const& TextBlock::content()
    {
        if (!document) Inlines();
        return *document;
    }

    TextBlock::Position TextBlock::pointer(int32_t offset, Affinity direction)
    {
        auto root = view();
        Xaml::DependencyObject parent = root;
        auto const& value = content();
        if (offset < 0 || offset > value.end()) return nullptr;
        for (auto const& section : value.sections)
            if (auto element = section.element.get())
            {
                auto node = get_self<Documents::implementation::TextElement>(element);
                if (offset > node->first && offset < node->last) parent = element;
            }
        return make<Documents::implementation::TextPointer>(parent, root, offset, direction);
    }

    TextBlock::Rect TextBlock::character(int32_t symbol, Affinity affinity)
    {
        auto position = content().index(symbol);
        BOOL trailing = affinity == Affinity::Backward && position;
        DWRITE_HIT_TEST_METRICS hit{};
        float x{}, y{};
        check_hresult(text_layout()->HitTestTextPosition(position - trailing, trailing, &x, &y, &hit));
        auto pad = Padding();
        return { x + float(pad.Left), y + float(pad.Top), 0, hit.height };
    }

    TextBlock::Position TextBlock::hit_text(winrt::Windows::Foundation::Point pt, Documents::Hyperlink* link)
    {
        auto const& value = content();
        auto pad = Padding();
        DWRITE_HIT_TEST_METRICS hit{};
        BOOL trailing{}, inside{};
        check_hresult(text_layout()->HitTestPoint(pt.X - float(pad.Left), pt.Y - float(pad.Top), &trailing, &inside, &hit));
        if (inside && link)
        {
            for (auto const& section : value.sections)
            {
                auto range = section.range;
                if (hit.textPosition >= range.startPosition && hit.textPosition - range.startPosition < range.length)
                    if (auto target = section.element.get().try_as<Documents::Hyperlink>()) { *link = target; break; }
            }
        }
        return pointer(value.position(hit.textPosition + (trailing ? hit.length : 0)),
            trailing ? Affinity::Backward : Affinity::Forward);
    }

    void TextBlock::Select(Position const& a, Position const& b)
    {
        if (!a || !b || a.VisualParent() != view() || b.VisualParent() != view()) throw hresult_invalid_argument();
        auto const& value = content();
        auto low = std::min(a.Offset(), b.Offset()), high = std::max(a.Offset(), b.Offset());
        if (low < 0 || high > value.end()) throw hresult_invalid_argument();

        // The source stores the document selection, including selections made
        // with the pointer or keyboard inside an overflow presenter.
        if (auto overflow = visual_parent().try_as<Controls::RichTextBlockOverflow>())
        {
            auto part = get_self<RichTextBlockOverflow>(overflow);
            if (auto source = part->source.get(); source && !part->dirty)
            {
                auto primary = get_self<RichTextBlock>(source)->presenter();
                auto text = get_self<TextBlock>(primary);
                auto const& document = text->content();
                auto limit = overflow.OverflowContentTarget() ? part->last : uint32_t(document.text.size());
                auto first = document.position(std::min(limit, part->first + value.index(low)));
                auto last = document.position(std::min(limit, part->first + value.index(high)));
                text->Select(text->pointer(first, Affinity::Forward), text->pointer(last, Affinity::Backward));
                return;
            }
        }

        select_local(low, high);
        auto source = owner.get().try_as<Controls::RichTextBlock>();
        if (!source) return;
        for (auto next = source.OverflowContentTarget(); next; next = next.OverflowContentTarget())
        {
            auto part = get_self<RichTextBlockOverflow>(next);
            auto current = part->body.get();
            if (!current || part->dirty) continue;
            auto page = get_self<TextBlock>(current);
            auto const& local = page->content();
            auto limit = next.OverflowContentTarget() ? part->last : part->first + uint32_t(local.text.size());
            auto translate = [&](int32_t symbol)
            {
                auto index = std::clamp(content().index(symbol), part->first, limit);
                return local.position(index - part->first);
            };
            page->select_local(translate(start), translate(end));
        }
    }

    void TextBlock::select_local(int32_t low, int32_t high)
    {
        if (low == start && high == end) return;
        auto const& value = content();
        start = low;
        end = high;
        auto offset = value.index(start);
        auto selected = hstring(std::wstring_view(value.text).substr(offset, value.index(end) - offset));
        update(SelectedTextDescriptor, Source::Inherited, box_value(selected));
        InvalidateMeasure();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBlock.SelectionChanged",
            self(), args.as<Xaml::RoutedEventArgs>());
        raise_text_event(Automation::Peers::AutomationEvents::TextPatternOnTextSelectionChanged);
    }

    void TextBlock::CopySelectionToClipboard()
    {
        auto text = SelectedText();
        if (text.empty()) return;
        namespace data = winrt::Windows::ApplicationModel::DataTransfer;
        data::DataPackage package;
        package.SetText(text);
        data::Clipboard::SetContent(package);
    }
#elif defined(WINUI_XAML_FROM_HYPERLINK)
    void TextBlock::focus_link(Documents::Hyperlink const& value, Xaml::FocusState state)
    {
        auto old = focusedLink.get();
        focusedLink = value;
        if (old && old != value) get_self<Link>(old)->set_focus(Xaml::FocusState::Unfocused);
        if (value && value == focusedLink.get()) get_self<Link>(value)->set_focus(state);
    }

    void TextBlock::class_PointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId) return;
        auto point = e.GetCurrentPoint(self());
        if (!point.Properties().IsLeftButtonPressed()) return;
        Documents::Hyperlink link{ nullptr };
        auto target = hit_text(point.Position(), &link);
        if (!link && !IsTextSelectionEnabled()) return;
        if (!CapturePointer(e.Pointer())) return;
        pointerId = e.Pointer().PointerId();
        anchor = target.Offset();
        pressedLink = link;
        e.Handled(true);
        if (Focus(Xaml::FocusState::Pointer)) focus_link(link, Xaml::FocusState::Pointer);
        if (!link) Select(target, target);
    }

    void TextBlock::class_PointerMoved(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId != e.Pointer().PointerId() || !IsTextSelectionEnabled() || pressedLink.get()) return;
        e.Handled(true);
        if (auto first = pointer(anchor, Affinity::Forward))
            Select(first, hit_text(e.GetCurrentPoint(self()).Position()));
    }

    void TextBlock::class_PointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId != e.Pointer().PointerId()) return;
        auto link = pressedLink.get();
        class_PointerMoved(e);
        class_PointerCaptureLost(e);
        e.Handled(true);
        if (link)
        {
            Documents::Hyperlink target{ nullptr };
            hit_text(e.GetCurrentPoint(self()).Position(), &target);
            if (target == link) get_self<Link>(link)->invoke();
        }
    }

    void TextBlock::class_PointerCaptureLost(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId != e.Pointer().PointerId()) return;
        pointerId.reset();
        pressedLink = {};
    }

    void TextBlock::class_KeyDown(Input::KeyRoutedEventArgs const& e)
    {
        using mux::runtime::Key;
        if (auto link = focusedLink.get(); link && e.Key() == Key::Enter)
        {
            e.Handled(true);
            get_self<Link>(link)->invoke();
        }
        else if (IsTextSelectionEnabled() && (GetKeyState(VK_CONTROL) & 0x8000))
        {
            if (e.Key() == Key::A) SelectAll();
            else if (e.Key() == Key::C) CopySelectionToClipboard();
            else return;
            e.Handled(true);
        }
    }
#else
#include "xaml/hosting/AlphaMask.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/IsTextTrimmedChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Media/FontFamily/FontFamily.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml.Documents/InlineCollection/InlineCollection.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml.Documents/TextHighlighter/TextHighlighter.h"
#include <d2d1_1.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        IDWriteFactory* factory()
        {
            static const auto shared = []
            {
                com_ptr<IDWriteFactory> value;
                check_hresult(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                    reinterpret_cast<IUnknown**>(value.put())));
                return value;
            }();
            return shared.get();
        }

        std::vector<DWRITE_LINE_METRICS> lines(IDWriteTextLayout* layout)
        {
            DWRITE_TEXT_METRICS metrics{};
            check_hresult(layout->GetMetrics(&metrics));
            std::vector<DWRITE_LINE_METRICS> result(metrics.lineCount);
            UINT32 count{};
            check_hresult(layout->GetLineMetrics(result.data(), metrics.lineCount, &count));
            result.resize(count);
            return result;
        }
    }

    void TextBlock::raise_text_event(Automation::Peers::AutomationEvents event)
    {
        // Only notify a peer that has already been requested. Rich text views
        // render through a private TextBlock but own the public text pattern.
        Xaml::UIElement target = view();
        if (auto overflow = visual_parent().try_as<Controls::RichTextBlockOverflow>()) target = overflow;
        if (auto current = node(target).peer.get()) current.RaiseAutomationEvent(event);
    }

    void TextBlock::changed(Property const& property)
    {
        if (&property == &IsTextTrimmedDescriptor || &property == &SelectedTextDescriptor) return;
        if (&property == &TextDescriptor)
        {
            if (!synchronizing)
            {
                if (auto list = inlines.get()) get_self<Documents::implementation::InlineCollection>(list)->attach(nullptr);
                inlines.set(nullptr);
                document.reset();
            }
            if (start || end)
            {
                start = end = 0;
                update(SelectedTextDescriptor, Source::Inherited, box_value(hstring{}));
            }
        }
        layout = nullptr;
        FrameworkElement::changed(property);
        if (&property == &TextDescriptor) raise_text_event(Automation::Peers::AutomationEvents::TextPatternOnTextChanged);
    }

    TextBlock::Size TextBlock::format(Size limit)
    {
        if (layout && limit == constraint) return desired;
        auto padding = Padding();
        float horizontal = float(padding.Left + padding.Right);
        float vertical = float(padding.Top + padding.Bottom);
        auto width = std::clamp(limit.Width - horizontal, 0.f, 1.e7f);
        auto height = std::clamp(limit.Height - vertical, 0.f, 1.e7f);
        auto text = Text();
        auto family = FontFamily();
        auto name = family ? family.Source() : Media::implementation::FontFamily::default_name();
        auto language = Language();
        float em = float(FontSize());
        com_ptr<IDWriteTextFormat> style;
        check_hresult(factory()->CreateTextFormat(name.c_str(), nullptr, DWRITE_FONT_WEIGHT(FontWeight().Weight),
            DWRITE_FONT_STYLE(FontStyle()), DWRITE_FONT_STRETCH(FontStretch()), em,
            language.empty() ? L"en-US" : language.c_str(), style.put()));
        auto wrap = TextWrapping();
        check_hresult(style->SetWordWrapping(wrap == Xaml::TextWrapping::NoWrap ? DWRITE_WORD_WRAPPING_NO_WRAP :
            wrap == Xaml::TextWrapping::WrapWholeWords ? DWRITE_WORD_WRAPPING_WHOLE_WORD : DWRITE_WORD_WRAPPING_WRAP));
        if (FlowDirection() == Xaml::FlowDirection::RightToLeft)
            check_hresult(style->SetReadingDirection(DWRITE_READING_DIRECTION_RIGHT_TO_LEFT));
        auto alignment = TextAlignment();
        if (alignment == Xaml::TextAlignment::Left) alignment = HorizontalTextAlignment();
        check_hresult(style->SetTextAlignment(alignment == Xaml::TextAlignment::Right ? DWRITE_TEXT_ALIGNMENT_TRAILING :
            alignment == Xaml::TextAlignment::Center ? DWRITE_TEXT_ALIGNMENT_CENTER :
            alignment == Xaml::TextAlignment::Justify ? DWRITE_TEXT_ALIGNMENT_JUSTIFIED : DWRITE_TEXT_ALIGNMENT_LEADING));
        if (LineHeight() > 0)
            check_hresult(style->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM,
                float(LineHeight()), std::min(float(LineHeight()), em)));

        com_ptr<IDWriteTextLayout> next;
        check_hresult(factory()->CreateTextLayout(text.c_str(), text.size(), style.get(), width, height, next.put()));
        DWRITE_TEXT_RANGE range{ 0, text.size() };
        if (CharacterSpacing())
            check_hresult(next.as<IDWriteTextLayout1>()->SetCharacterSpacing(0, float(CharacterSpacing()) * em / 1000, 0, range));
        using Decoration = winrt::Windows::UI::Text::TextDecorations;
        auto decorations = TextDecorations();
        if ((decorations & Decoration::Underline) != Decoration::None) check_hresult(next->SetUnderline(true, range));
        if ((decorations & Decoration::Strikethrough) != Decoration::None) check_hresult(next->SetStrikethrough(true, range));

        if (document) document->format(next.get());
        auto metrics = lines(next.get());
        size_t count = metrics.size();
        if (MaxLines() > 0 && count > size_t(MaxLines()))
        {
            count = size_t(MaxLines());
            float extent{};
            for (size_t i = 0; i < count; ++i) extent += metrics[i].height;
            height = std::min(height, extent);
            check_hresult(next->SetMaxHeight(height));
        }
        auto trimming = TextTrimming();
        if (trimming == Xaml::TextTrimming::CharacterEllipsis || trimming == Xaml::TextTrimming::WordEllipsis)
        {
            DWRITE_TRIMMING options{ trimming == Xaml::TextTrimming::WordEllipsis ?
                DWRITE_TRIMMING_GRANULARITY_WORD : DWRITE_TRIMMING_GRANULARITY_CHARACTER };
            com_ptr<IDWriteInlineObject> ellipsis;
            check_hresult(factory()->CreateEllipsisTrimmingSign(style.get(), ellipsis.put()));
            check_hresult(next->SetTrimming(&options, ellipsis.get()));
            metrics = lines(next.get());
        }

        visible = 0;
        float bottom{};
        for (size_t i = 0; i < count && i < metrics.size(); ++i)
        {
            bottom += metrics[i].height;
            if (bottom > height + .001f) break;
            visible += metrics[i].length;
        }
        DWRITE_TEXT_METRICS measure{};
        check_hresult(next->GetMetrics(&measure));
        trimmed = count < measure.lineCount || std::any_of(metrics.begin(), metrics.end(),
            [](auto const& line) { return line.isTrimmed; }) ||
            (trimming != Xaml::TextTrimming::None && (measure.width > width || measure.height > height));
        baseline = padding.Top + (metrics.empty() ? 0 : metrics.front().baseline);
        constraint = limit;
        desired = { std::min(width, measure.widthIncludingTrailingWhitespace) + horizontal,
            std::min(height, measure.height) + vertical };
        layout = std::move(next);
        return desired;
    }

    TextBlock::Size TextBlock::MeasureOverride(Size const& size)
    {
        return format(size);
    }

    TextBlock::Size TextBlock::ArrangeOverride(Size const& size)
    {
        format(size);
        if (trimmed != IsTextTrimmed())
        {
            update(IsTextTrimmedDescriptor, Source::Inherited, box_value(trimmed));
            using Args = Controls::IsTextTrimmedChangedEventArgs;
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TextBlock, Args>>(
                L"Microsoft.UI.Xaml.Controls.TextBlock.IsTextTrimmedChanged",
                self().as<Controls::TextBlock>(), make<IsTextTrimmedChangedEventArgs>());
        }
        return size;
    }

    TextBlock::Highlights TextBlock::TextHighlighters()
    {
        if (!highlights.get())
        {
            auto items = make_self<mux::runtime::ObjectVector<Documents::TextHighlighter>>();
            items->changed = [weak = get_weak()](auto const& old, auto const& next)
            {
                if (auto owner = weak.get())
                {
                    using Entry = Documents::implementation::TextHighlighter;
                    for (auto const& item : old) get_self<Entry>(item)->owner = {};
                    for (auto const& item : next) get_self<Entry>(item)->owner = owner->view();
                    owner->InvalidateMeasure();
                }
            };
            highlights.set(items.as<Highlights>());
        }
        return highlights.get();
    }

    void TextBlock::render(Surface& surface, Rect const& rect, double opacity)
    {
        if (!layout || Text().empty()) return;
        auto padding = Padding();
        Surface::Fill fill{ { rect.X + float(padding.Left), rect.Y + float(padding.Top),
            layout->GetMaxWidth(), layout->GetMaxHeight() } };
        auto options = D2D1_DRAW_TEXT_OPTIONS_CLIP;
        if (IsColorFontEnabled()) options |= D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT;
        fill.draw = [value = layout, options](ID2D1RenderTarget* target, ID2D1Brush* brush)
        {
            target->DrawTextLayout({}, value.get(), brush, options);
        };
        struct Highlight { Rect area; Media::Brush foreground; };
        std::vector<Highlight> overlays;
        auto mark = [&](uint32_t offset, uint32_t count, Media::Brush const& background, Media::Brush const& foreground)
        {
            auto length = Text().size();
            if (!count || offset >= length || (!background && !foreground)) return;
            count = std::min(count, length - offset);
            UINT32 required{};
            auto status = layout->HitTestTextRange(offset, count, 0, 0, nullptr, 0, &required);
            if (status != E_NOT_SUFFICIENT_BUFFER) check_hresult(status);
            std::vector<DWRITE_HIT_TEST_METRICS> hits(required);
            check_hresult(layout->HitTestTextRange(offset, count, 0, 0, hits.data(), required, &required));
            for (auto const& hit : hits)
            {
                if (!hit.width || !hit.height) continue;
                if (background) surface.fill({ fill.bounds.X + hit.left, fill.bounds.Y + hit.top,
                    hit.width, hit.height }, background, opacity);
                if (foreground) overlays.push_back({ { hit.left, hit.top, hit.width, hit.height }, foreground });
            }
        };
        if (document)
            for (auto const& section : document->sections)
                if (auto element = section.element.get())
                    mark(section.range.startPosition, section.range.length, nullptr, element.Foreground());
        if (auto list = highlights.get())
            for (auto const& item : list)
                for (auto const& range : item.Ranges())
                    if (range.StartIndex >= 0 && range.Length > 0)
                        mark(range.StartIndex, range.Length, item.Background(), item.Foreground());
        if (document && end > start)
        {
            auto color = SelectionHighlightColor();
            if (!color) color = Media::SolidColorBrush({ 160, 0, 120, 215 });
            mark(document->index(start), document->index(end) - document->index(start), color, nullptr);
        }
        surface.shape(fill, Foreground(), opacity);
        auto draw = fill.draw;
        for (auto const& overlay : overlays)
        {
            fill.draw = [draw, r = overlay.area](ID2D1RenderTarget* target, ID2D1Brush* brush)
            {
                target->PushAxisAlignedClip({ r.X, r.Y, r.X + r.Width, r.Y + r.Height }, D2D1_ANTIALIAS_MODE_ALIASED);
                draw(target, brush);
                target->PopAxisAlignedClip();
            };
            surface.shape(fill, overlay.foreground, opacity);
        }
    }

    UI::Composition::CompositionBrush TextBlock::GetAlphaMask()
    {
        tracking.check_thread();
        auto compositor = GetVisualInternal().Compositor();
        if (!mask || mask->brush.Compositor() != compositor)
            mask = std::make_shared<mux::runtime::AlphaMask>(compositor);
        mask->update(RenderSize(), layoutScale, [this](auto& frame, auto area, double opacity) { render(frame, area, opacity); });
        return mask->brush;
    }

    void TextBlock::paint(Surface& surface, Rect const& rect, double opacity)
    {
        render(surface, rect, opacity);
        if (mask) mask->update(RenderSize(), layoutScale, [this](auto& frame, auto area, double alpha) { render(frame, area, alpha); });
    }

    double TextBlock::DefaultFontSize() { return 14; }

    winrt::Windows::UI::Text::FontWeight TextBlock::DefaultFontWeight() { return { 400 }; }

    winrt::Windows::UI::Text::FontStretch TextBlock::DefaultFontStretch() { return winrt::Windows::UI::Text::FontStretch::Normal; }

    Xaml::TextWrapping TextBlock::DefaultTextWrapping() { return Xaml::TextWrapping::NoWrap; }

    Xaml::TextAlignment TextBlock::DefaultTextAlignment() { return Xaml::TextAlignment::Left; }

    Xaml::TextAlignment TextBlock::DefaultHorizontalTextAlignment() { return Xaml::TextAlignment::Left; }

    bool TextBlock::DefaultIsColorFontEnabled() { return true; }

    bool TextBlock::DefaultIsTextScaleFactorEnabled() { return true; }

    Media::FontFamily TextBlock::DefaultFontFamily() { return Media::FontFamily::XamlAutoFontFamily(); }

    Media::Brush TextBlock::DefaultForeground() { return Media::SolidColorBrush({ 255, 0, 0, 0 }); }

    double TextBlock::BaselineOffset() const { return baseline; }

    TextBlock::Position TextBlock::ContentStart() { return pointer(0, Affinity::Forward); }

    TextBlock::Position TextBlock::ContentEnd() { return pointer(content().end(), Affinity::Backward); }

    TextBlock::Position TextBlock::SelectionStart() { return pointer(start, Affinity::Forward); }

    TextBlock::Position TextBlock::SelectionEnd() { return pointer(end, Affinity::Backward); }

    void TextBlock::SelectAll() { Select(ContentStart(), ContentEnd()); }

    com_ptr<IDWriteTextLayout> TextBlock::text_layout()
    {
        if (!layout) format(bounds.Width > 0 ? RenderSize() : Size{ INFINITY, INFINITY });
        return layout;
    }

    void TextBlock::class_PointerCanceled(Input::PointerRoutedEventArgs const& e) { class_PointerCaptureLost(e); }

    void TextBlock::class_LostFocus(Xaml::RoutedEventArgs const&) { focus_link(nullptr, Xaml::FocusState::Unfocused); }

    Xaml::FrameworkElement TextBlock::view()
    {
        auto current = owner.get();
        return current ? current : self().as<Xaml::FrameworkElement>();
    }
}
#endif
