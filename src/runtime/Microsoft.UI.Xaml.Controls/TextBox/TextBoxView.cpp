// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.mux.h"
#include "runtime/winrt/Host.h"
#include <d2d1_1.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using VisibilityState = Xaml::Visibility;

    TextBox::Visual TextBox::default_content()
    {
        // Retain local values and style setters when supplying the built-in template defaults.
        auto thickness = [&](Property const& property, hstring const& name, Xaml::Thickness fallback)
        {
            if (auto themed = resource(name)) fallback = themed->try_as<Xaml::Thickness>().value_or(fallback);
            update(property, Source::Inherited, box_value(fallback));
        };
        thickness(PaddingDescriptor, L"TextControlThemePadding", { 10, 5, 6, 6 });
        thickness(BorderThicknessDescriptor, L"TextControlBorderThemeThickness", { 1, 1, 1, 1 });
        using Color = winrt::Windows::UI::Color;
        auto dark = ActualTheme() == Xaml::ElementTheme::Dark;
        auto brush = [&](Property const& property, hstring const& name, Color fallback)
        {
            Media::Brush value{ nullptr };
            if (auto themed = resource(name)) value = themed->try_as<Media::Brush>();
            if (!value) value = Media::SolidColorBrush(fallback);
            update(property, Source::Inherited, value);
        };
        brush(ForegroundDescriptor, L"TextControlForeground", dark ? Color{ 255, 255, 255, 255 } : Color{ 228, 0, 0, 0 });
        brush(BackgroundDescriptor, L"TextControlBackground", dark ? Color{ 15, 255, 255, 255 } : Color{ 179, 255, 255, 255 });
        brush(BorderBrushDescriptor, L"TextControlBorderBrush", dark ? Color{ 36, 255, 255, 255 } : Color{ 36, 0, 0, 0 });
        brush(PlaceholderForegroundDescriptor, L"TextControlPlaceholderForeground",
            dark ? Color{ 200, 255, 255, 255 } : Color{ 154, 0, 0, 0 });
        if (auto themed = resource(L"TextControlSelectionHighlightColor"))
            if (auto color = themed->try_as<Media::SolidColorBrush>())
                update(SelectionHighlightColorDescriptor, Source::Inherited, color);
        Controls::Grid face;
        if (auto width = resource(L"TextControlThemeMinWidth")) face.MinWidth(width->try_as<double>().value_or(0));
        if (auto height = resource(L"TextControlThemeMinHeight"))
        {
            auto m = inset();
            face.MinHeight(std::max(0., height->try_as<double>().value_or(32) - m.Top - m.Bottom));
        }
        Controls::ScrollViewer viewer;
        viewer.Name(L"ContentElement");
        viewer.IsTabStop(false);
        viewer.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Hidden);
        face.Children().Append(viewer);
        Controls::TextBlock hint;
        hint.Name(L"PlaceholderTextContentPresenter");
        hint.IsHitTestVisible(false);
        face.Children().Append(hint);
        Controls::Button clear;
        clear.Name(L"DeleteButton");
        clear.Content(box_value(L"\xd7"));
        clear.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        clear.IsTabStop(false);
        clear.Width(28);
        face.Children().Append(clear);
        auto layout = text_entry::layout(face);
        stack = layout;
        return layout;
    }

    Controls::TextBlock TextBox::display()
    {
        if (auto value = presenter.get()) return value;
        Controls::TextBlock block;
        block.IsHitTestVisible(false);
        presenter.set(block);
        refresh();
        return block;
    }

    void TextBox::OnApplyTemplate()
    {
        if (auto button = clearButton.get()) button.Click(clearClick);
        if (auto old = scroller.get()) old.Content(nullptr);
        presenter.set(nullptr);
        scroller = GetTemplateChild(L"ContentElement").try_as<Controls::ScrollViewer>();
        placeholder = GetTemplateChild(L"PlaceholderTextContentPresenter").try_as<Controls::TextBlock>();
        clearButton = GetTemplateChild(L"DeleteButton").try_as<Controls::Primitives::ButtonBase>();
        if (auto button = clearButton.get())
            clearClick = button.Click([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get(); owner && !owner->IsReadOnly())
                {
                    owner->replace(0, int32_t(owner->Text().size()), {}, true);
                    owner->Focus(Xaml::FocusState::Pointer);
                }
            });
        if (auto viewer = scroller.get())
        {
            Controls::Grid content;
            content.Children().Append(display());
            Controls::Canvas overlay;
            overlay.IsHitTestVisible(false);
            Controls::Border bar;
            cursor = bar;
            bar.Width(1);
            overlay.Children().Append(bar);
            content.Children().Append(overlay);
            viewer.Content(content);
        }
        refresh();
    }

    void TextBox::refresh()
    {
        auto block = presenter.get();
        if (!block) return;
        auto text = Text();
        auto view = get_self<TextBlock>(block);
        if (protectedInput) block.Opacity(protectedInput->revealed ? 0. : 1.);
        if (auto rich = richInput; rich && (rich->dirty || !view->document || block.Text() != text))
        {
            rich->dirty = false;
            rich->format(block);
        }
        else if (!view->document || block.Text() != text)
        {
            // A plain run has no element boundaries: text offsets are UTF-16 indices.
            mux::runtime::TextContent content;
            content.append(std::wstring_view(text));
            view->display(std::move(content));
        }
        auto flow = FlowDirection();
        if (TextReadingOrder() == Xaml::TextReadingOrder::DetectFromContent)
        {
            for (auto ch : text)
            {
                WORD kind{};
                if (!GetStringTypeW(CT_CTYPE2, &ch, 1, &kind)) break;
                if (kind == C2_RIGHTTOLEFT || kind == C2_LEFTTORIGHT)
                {
                    flow = kind == C2_RIGHTTOLEFT ? Xaml::FlowDirection::RightToLeft : Xaml::FlowDirection::LeftToRight;
                    break;
                }
            }
        }
        auto style = [&](Controls::TextBlock const& target)
        {
            if (FontFamily()) target.FontFamily(FontFamily());
            else target.ClearValue(Controls::TextBlock::FontFamilyProperty());
            target.FontSize(FontSize() > 0 ? FontSize() : TextBlock::DefaultFontSize());
            target.FontWeight(FontWeight().Weight ? FontWeight() : TextBlock::DefaultFontWeight());
            target.FontStretch(int(FontStretch()) ? FontStretch() : TextBlock::DefaultFontStretch());
            target.FontStyle(FontStyle());
            target.Language(Language());
            target.FlowDirection(flow);
            target.CharacterSpacing(CharacterSpacing());
            target.TextWrapping(TextWrapping());
            target.TextAlignment(TextAlignment());
            target.IsColorFontEnabled(IsColorFontEnabled());
        };
        style(block);
        if (Foreground()) block.Foreground(Foreground());
        else block.ClearValue(Controls::TextBlock::ForegroundProperty());
        if (auto hint = placeholder.get())
        {
            style(hint);
            hint.Text(PlaceholderText());
            if (PlaceholderForeground()) hint.Foreground(PlaceholderForeground());
            else if (!Template()) hint.ClearValue(Controls::TextBlock::ForegroundProperty());
            hint.Visibility(text.empty() ? VisibilityState::Visible : VisibilityState::Collapsed);
        }
        if (auto viewer = scroller.get())
            viewer.HorizontalScrollBarVisibility(TextWrapping() == Xaml::TextWrapping::NoWrap ?
                Controls::ScrollBarVisibility::Hidden : Controls::ScrollBarVisibility::Disabled);
        text_entry::labels(*this, Header(), HeaderTemplate(), Description());
#ifdef MUX_PRERELEASE
        if (auto layout = stack.get())
            layout.Orientation(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ?
                Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
#endif
        refresh_selection();
        update_state(true);
    }

    void TextBox::refresh_selection()
    {
        auto block = presenter.get();
        if (!block) return;
        auto focused = FocusState() != Xaml::FocusState::Unfocused;
        auto brush = focused ? SelectionHighlightColor() : SelectionHighlightColorWhenNotFocused();
        block.SelectionHighlightColor(brush);
        auto view = get_self<TextBlock>(block);
        view->start = SelectionStart();
        view->end = view->start + (focused || brush ? SelectionLength() : 0);
        block.InvalidateMeasure();
        if (auto bar = cursor.get())
        {
            bar.Background(block.Foreground());
            bool visible = focused && IsEnabled() && !IsReadOnly() && anchor == caret;
            bar.Visibility(visible ? VisibilityState::Visible : VisibilityState::Collapsed);
            bar.Opacity(1);
            blink(visible);
        }
        InvalidateArrange();
    }

    void TextBox::blink(bool visible)
    {
        if (blinkTimer) blinkTimer.Stop();
        if (!visible) return;
        auto delay = GetCaretBlinkTime();
        if (!delay || delay == INFINITE) return;
        if (!blinkTimer)
        {
            auto queue = DispatcherQueue();
            if (!queue) return;
            blinkTimer = queue.CreateTimer();
            blinkTimer.IsRepeating(true);
            blinkTimer.Tick([weak = get_weak()](auto const& timer, auto const&)
            {
                auto owner = weak.get();
                auto bar = owner ? owner->cursor.get() : nullptr;
                if (!bar || bar.Visibility() != VisibilityState::Visible) timer.Stop();
                else bar.Opacity(bar.Opacity() ? 0. : 1.);
            });
        }
        blinkTimer.Interval(std::chrono::milliseconds(delay));
        blinkTimer.Start();
    }

    void TextBox::move_caret()
    {
        auto block = presenter.get();
        if (!block) return;
        if (auto layout = password_layout())
        {
            float x{}, y{};
            DWRITE_HIT_TEST_METRICS metrics{};
            check_hresult(layout->HitTestTextPosition(caret, FALSE, &x, &y, &metrics));
            auto viewer = scroller.get();
            auto width = std::max(0.f, float(viewer.ActualWidth()) - 1);
            auto& offset = protectedInput->offset;
            offset = std::clamp(offset, x - width, x);
            if (auto bar = cursor.get())
            {
                bar.Height(metrics.height);
                Controls::Canvas::SetLeft(bar, x - offset + viewer.HorizontalOffset());
                Controls::Canvas::SetTop(bar, y);
            }
            return;
        }
        auto rect = get_self<TextBlock>(block)->character(caret, Documents::LogicalDirection::Forward);
        if (auto bar = cursor.get())
        {
            bar.Height(rect.Height);
            Controls::Canvas::SetLeft(bar, std::min(double(rect.X), std::max(0., block.ActualWidth() - 1)));
            Controls::Canvas::SetTop(bar, rect.Y);
        }
        if (auto viewer = scroller.get(); viewer && std::exchange(reveal, false))
        {
            auto x = std::clamp(viewer.HorizontalOffset(), rect.X - std::max(0., viewer.ViewportWidth() - 1), double(rect.X));
            auto y = std::clamp(viewer.VerticalOffset(), rect.Y - std::max(0., viewer.ViewportHeight() - rect.Height), double(rect.Y));
            viewer.ChangeView(x, y, nullptr, true);
        }
    }

    TextBox::Size TextBox::ArrangeOverride(Size const& size)
    {
        auto result = Control::ArrangeOverride(size);
        move_caret();
        if (inputWindow) position_ime();
        update_state(false);
        return result;
    }

    void TextBox::update_state(bool transitions)
    {
        auto focused = FocusState() != Xaml::FocusState::Unfocused;
        auto clear = !protectedInput && !richInput && ActualWidth() >= 5 * std::max(14., FontSize()) && focused && !Text().empty() &&
            !IsReadOnly() && TextWrapping() == Xaml::TextWrapping::NoWrap && !AcceptsReturn();
        if (auto button = clearButton.get()) button.Visibility(clear ? VisibilityState::Visible : VisibilityState::Collapsed);
        if (auto viewer = scroller.get(); viewer && !Template()) viewer.Margin({ 0, 0, clear ? 28. : 0., 0 });
        if (Template())
        {
            go_to_state(!IsEnabled() ? L"Disabled" : focused ? L"Focused" : pointerOver ? L"PointerOver" : L"Normal", transitions);
            go_to_state(clear ? L"ButtonVisible" : L"ButtonCollapsed", transitions);
#ifdef MUX_PRERELEASE
            go_to_state(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ? L"LeftHeader" : L"TopHeader", transitions);
#endif
        }
    }

    TextBox::Rect TextBox::character(int32_t index, bool trailing)
    {
        auto block = display();
        auto position = get_self<TextBlock>(block)->character(index + int(trailing),
            trailing ? Documents::LogicalDirection::Backward : Documents::LogicalDirection::Forward);
        if (scroller.get())
        {
            auto pt = block.TransformToVisual(self()).TransformPoint({ position.X, position.Y });
            position.X = pt.X;
            position.Y = pt.Y;
        }
        if (trailing) position.X -= float(CharacterSpacing() * block.FontSize() / 1000.);
        return position;
    }

    TextBox::Rect TextBox::GetRectFromCharacterIndex(int32_t index, bool trailing)
    {
        if (index < 0 || uint32_t(index) >= Text().size()) throw hresult_invalid_argument();
        return character(index, trailing);
    }

    int32_t TextBox::hit(Point point)
    {
        if (auto layout = password_layout())
        {
            point = TransformToVisual(scroller.get()).TransformPoint(point);
            BOOL trailing{}, inside{};
            DWRITE_HIT_TEST_METRICS hit{};
            check_hresult(layout->HitTestPoint(point.X + protectedInput->offset, point.Y, &trailing, &inside, &hit));
            return int32_t(hit.textPosition + (trailing ? hit.length : 0));
        }
        auto block = display();
        if (scroller.get()) point = TransformToVisual(block).TransformPoint(point);
        auto position = get_self<TextBlock>(block)->hit_text(point);
        return position ? position.Offset() : 0;
    }

    void TextBox::reveal_password(bool visible)
    {
        if (!protectedInput || protectedInput->revealed == visible) return;
        protectedInput->revealed = visible;
        protectedInput->offset = 0;
        if (auto block = presenter.get()) block.Opacity(visible ? 0. : 1.);
        reveal = true;
        InvalidateArrange();
    }

    // Borrow the masked presenter's text format. Only DirectWrite sees the revealed characters.
    // Neither the TextBlock nor its automation peer ever receives a plaintext Text property.
    com_ptr<IDWriteTextLayout> TextBox::password_layout()
    {
        auto sink = protectedInput;
        if (!sink || !sink->revealed) return {};
        auto viewer = scroller.get();
        auto block = presenter.get();
        if (!block || !viewer || viewer.ActualWidth() <= 0 || viewer.ActualHeight() <= 0) return {};
        auto text = sink->read();
        if (text.empty()) return {};
        static const auto factory = []
        {
            com_ptr<IDWriteFactory> value;
            check_hresult(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                reinterpret_cast<IUnknown**>(value.put())));
            return value;
        }();
        auto format = get_self<TextBlock>(block)->text_layout();
        com_ptr<IDWriteTextLayout> layout;
        check_hresult(factory->CreateTextLayout(text.c_str(), text.size(), format.get(),
            float(viewer.ActualWidth()), float(viewer.ActualHeight()), layout.put()));
        check_hresult(layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP));
        return layout;
    }

    void TextBox::paint(Surface& surface, Rect const& rect, double opacity)
    {
        Control::paint(surface, rect, opacity);
        auto layout = password_layout();
        if (!layout) return;
        auto origin = scroller.get().TransformToVisual(self()).TransformPoint({});
        auto width = layout->GetMaxWidth(), height = layout->GetMaxHeight();
        auto offset = protectedInput->offset;
        auto x = rect.X + origin.X, y = rect.Y + origin.Y;
        if (SelectionLength() && FocusState() != Xaml::FocusState::Unfocused)
        {
            UINT32 count{};
            auto status = layout->HitTestTextRange(SelectionStart(), SelectionLength(), -offset, 0, nullptr, 0, &count);
            if (status != E_NOT_SUFFICIENT_BUFFER) check_hresult(status);
            std::vector<DWRITE_HIT_TEST_METRICS> ranges(count);
            check_hresult(layout->HitTestTextRange(SelectionStart(), SelectionLength(), -offset, 0, ranges.data(), count, &count));
            auto color = SelectionHighlightColor();
            if (!color) color = Media::SolidColorBrush({ 160, 0, 120, 215 });
            for (auto const& range : ranges)
            {
                auto left = std::max(0.f, range.left), right = std::min(width, range.left + range.width);
                if (right > left) surface.fill({ x + left, y + range.top, right - left, range.height }, color, opacity);
            }
        }
        Surface::Fill fill{ { x, y, width, height } };
        fill.draw = [layout, offset, width, height](ID2D1RenderTarget* target, ID2D1Brush* brush)
        {
            target->PushAxisAlignedClip({ 0, 0, width, height }, D2D1_ANTIALIAS_MODE_ALIASED);
            target->DrawTextLayout({ -offset, 0 }, layout.get(), brush, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
            target->PopAxisAlignedClip();
        };
        surface.shape(std::move(fill), presenter.get().Foreground(), opacity);
    }
}
