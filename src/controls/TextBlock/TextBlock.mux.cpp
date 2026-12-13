// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/IsTextTrimmedChangedEventArgs/IsTextTrimmedChangedEventArgs.mux.h"
#include "controls/TextBlock/TextBlock.mux.h"
#include "runtime/FontFamily/FontFamily.mux.h"
#include "runtime/FrameworkElement/FrameworkElement.mux.h"
#include "runtime/WinRT/Host.h"
#include "runtime/InlineCollection/InlineCollection.mux.h"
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

    void TextBlock::paint(Surface& surface, Rect const& rect, double opacity)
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
        surface.shape(std::move(fill), Foreground(), opacity);
    }
}
