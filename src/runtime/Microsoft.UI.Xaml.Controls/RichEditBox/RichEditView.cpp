// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContextMenuEventArgs/ContextMenuEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        template<class Args>
        using RichHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Args>;
    }

    RichEditBox::Visual RichEditBox::default_content()
    {
        Controls::TextBox face;
        face.Name(L"RichEditInput");
        auto root = text_entry::layout(face);
        stack = root;
        update(TextWrappingDescriptor, Source::Inherited, box_value(Xaml::TextWrapping::Wrap));
        if (ReadLocalValue(ContextFlyoutProperty()) == Xaml::DependencyProperty::UnsetValue() && !ContextFlyout())
            update(ContextFlyoutDescriptor, Source::Inherited, Controls::TextCommandBarFlyout{});
        if (ReadLocalValue(SelectionFlyoutProperty()) == Xaml::DependencyProperty::UnsetValue() && !SelectionFlyout())
        {
            Controls::TextCommandBarFlyout flyout;
            flyout.ShowMode(Primitives::FlyoutShowMode::Transient);
            update(SelectionFlyoutDescriptor, Source::Inherited, flyout);
        }
        return root;
    }

    void RichEditBox::detach()
    {
        textChange.revoke();
        compositionStarted.revoke();
        compositionChanged.revoke();
        compositionEnded.revoke();
        candidate.revoke();
        context.revoke();
        copy.revoke();
        cut.revoke();
        paste.revoke();
        if (auto old = input.get()) get_self<TextBox>(old)->richInput.reset();
        input = {};
        if (auto viewer = scroller.get()) viewer.Content(nullptr);
        scroller = {};
        runs.clear();
        compositionLength = 0;
        if (std::exchange(grouping, false)) Document().EndUndoGroup();
    }

    void RichEditBox::attach(Controls::TextBox const& view)
    {
        input = view;
        view.IsTabStop(false);
        Automation::AutomationProperties::SetAccessibilityView(view, Automation::Peers::AccessibilityView::Raw);
        auto weak = get_weak();
        auto sink = std::make_shared<TextBox::RichInput>();
        sink->owner = self().as<Controls::RichEditBox>();
        sink->replace = [weak](int32_t first, int32_t count, std::wstring_view value)
        {
            if (auto owner = weak.get()) owner->replace(first, count, value);
        };
        sink->select = [weak](int32_t anchor, int32_t caret)
        {
            auto owner = weak.get();
            return owner && owner->select(anchor, caret);
        };
        sink->format = [weak](Controls::TextBlock const& block)
        {
            if (auto owner = weak.get()) owner->format(block);
        };
        get_self<TextBox>(view)->richInput = std::move(sink);

        textChange = view.TextChanging(auto_revoke, [weak](Controls::TextBox const& sender, auto const&)
        {
            if (auto owner = weak.get()) owner->composing(sender.Text());
        });
        compositionStarted = view.TextCompositionStarted(auto_revoke, [weak](auto const&, Controls::TextCompositionStartedEventArgs const& args)
        {
            if (auto owner = weak.get())
            {
                if (!owner->grouping)
                {
                    owner->Document().BeginUndoGroup();
                    owner->grouping = true;
                }
                owner->compositionStart = args.StartIndex();
                owner->compositionLength = args.Length();
                owner->raise<RichHandler<Controls::TextCompositionStartedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.RichEditBox.TextCompositionStarted", owner->self().as<Controls::RichEditBox>(), args);
            }
        });
        compositionChanged = view.TextCompositionChanged(auto_revoke, [weak](auto const&, Controls::TextCompositionChangedEventArgs const& args)
        {
            if (auto owner = weak.get())
            {
                owner->compositionStart = args.StartIndex();
                owner->compositionLength = args.Length();
                owner->raise<RichHandler<Controls::TextCompositionChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.RichEditBox.TextCompositionChanged", owner->self().as<Controls::RichEditBox>(), args);
            }
        });
        compositionEnded = view.TextCompositionEnded(auto_revoke, [weak](auto const&, Controls::TextCompositionEndedEventArgs const& args)
        {
            if (auto owner = weak.get())
            {
                if (std::exchange(owner->grouping, false)) owner->Document().EndUndoGroup();
                owner->compositionStart = args.StartIndex();
                owner->compositionLength = args.Length();
                owner->sync_text();
                owner->raise<RichHandler<Controls::TextCompositionEndedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.RichEditBox.TextCompositionEnded", owner->self().as<Controls::RichEditBox>(), args);
            }
        });
        candidate = view.CandidateWindowBoundsChanged(auto_revoke, [weak](auto const&, Controls::CandidateWindowBoundsChangedEventArgs const& args)
        {
            if (auto owner = weak.get())
                owner->raise<RichHandler<Controls::CandidateWindowBoundsChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.RichEditBox.CandidateWindowBoundsChanged", owner->self().as<Controls::RichEditBox>(), args);
        });
        context = view.ContextMenuOpening(auto_revoke, [weak](auto const&, Controls::ContextMenuEventArgs const& args)
        {
            if (auto owner = weak.get()) owner->menu(args);
        });
        // RichEdit raises its own cancelable clipboard notifications. Consume
        // the inner plain-text operation so the RTF and image formats survive.
        copy = view.CopyingToClipboard(auto_revoke, [weak](auto const&, Controls::TextControlCopyingToClipboardEventArgs const& args)
        {
            args.Handled(true);
            if (auto owner = weak.get()) owner->Document().Selection().Copy();
        });
        cut = view.CuttingToClipboard(auto_revoke, [weak](auto const&, Controls::TextControlCuttingToClipboardEventArgs const& args)
        {
            args.Handled(true);
            if (auto owner = weak.get(); owner && !owner->IsReadOnly()) owner->Document().Selection().Cut();
        });
        paste = view.Paste(auto_revoke, [weak](auto const&, Controls::TextControlPasteEventArgs const& args)
        {
            args.Handled(true);
            if (auto owner = weak.get(); owner && !owner->IsReadOnly())
                if (auto selection = owner->Document().Selection(); selection.CanPaste(0)) selection.Paste(0);
        });
    }

    void RichEditBox::menu(Controls::ContextMenuEventArgs const& args)
    {
        args.Handled(true);
        auto source = self();
        auto point = input.get().TransformToVisual(source).TransformPoint({ float(args.CursorLeft()), float(args.CursorTop()) });
        auto routed = make<ContextMenuEventArgs>(source, point.X, point.Y);
        raise<Controls::ContextMenuOpeningEventHandler>(L"Microsoft.UI.Xaml.Controls.RichEditBox.ContextMenuOpening", source, routed);
        if (!routed.Handled())
            if (auto flyout = ContextFlyout())
            {
                Primitives::FlyoutShowOptions options;
                options.Position(point);
                flyout.ShowAt(source, options);
            }
    }

    void RichEditBox::OnApplyTemplate()
    {
        detach();
        auto view = GetTemplateChild(L"RichEditInput").try_as<Controls::TextBox>();
        auto viewer = GetTemplateChild(L"ContentElement").try_as<Controls::ScrollViewer>();
        if (!view && viewer)
        {
            view = Controls::TextBox{};
            view.Name(L"RichEditInput");
            view.BorderThickness({});
            view.Padding({});
            view.Background(Media::SolidColorBrush({ 0, 0, 0, 0 }));
            scroller = viewer;
        }
        if (!view) return;
        attach(view);
        sync_properties();
        sync_text();
        if (scroller.get()) viewer.Content(view);
        update_state(false);
    }

    Controls::TextBox RichEditBox::editor()
    {
        if (!applied) ApplyTemplate();
        return input.get();
    }

    void RichEditBox::hint()
    {
        auto view = input.get();
        if (!view) return;
        if (auto label = GetTemplateChild(L"PlaceholderTextContentPresenter").try_as<Controls::TextBlock>())
        {
            label.Text(PlaceholderText());
            label.Visibility(view.Text().empty() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        else view.PlaceholderText(PlaceholderText());
    }

    void RichEditBox::sync_properties()
    {
        auto view = input.get();
        if (!view) return;
        text_entry::labels(*this, Header(), HeaderTemplate(), Description());
        text_entry::editor_style(*this, view);
        view.IsReadOnly(IsReadOnly());
        view.MaxLength(MaxLength());
        view.AcceptsReturn(AcceptsReturn());
        view.CharacterCasing(CharacterCasing());
        view.TextWrapping(TextWrapping());
        view.TextAlignment(TextAlignment());
        view.TextReadingOrder(TextReadingOrder());
        view.SelectionHighlightColor(SelectionHighlightColor());
        view.SelectionHighlightColorWhenNotFocused(SelectionHighlightColorWhenNotFocused());
        view.InputScope(InputScope());
        view.IsColorFontEnabled(IsColorFontEnabled());
        view.IsSpellCheckEnabled(IsSpellCheckEnabled());
        view.IsTextPredictionEnabled(IsTextPredictionEnabled());
        view.PreventKeyboardDisplayOnProgrammaticFocus(PreventKeyboardDisplayOnProgrammaticFocus());
        view.DesiredCandidateWindowAlignment(DesiredCandidateWindowAlignment());
        view.SelectionFlyout(SelectionFlyout());
        hint();
#ifdef MUX_PRERELEASE
        if (auto root = stack.get())
            root.Orientation(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ?
                Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
#endif
    }

    void RichEditBox::format(Controls::TextBlock const& block)
    {
        using Decorations = winrt::Windows::UI::Text::TextDecorations;
        using Effect = UI::Text::FormatEffect;
        auto doc = Document();
        auto text = plain_text();
        mux::runtime::TextContent content;
        // Run boundaries are not editable characters. Preserve the one-to-one
        // mapping between TOM, IME and DirectWrite UTF-16 offsets.
        content.append(std::wstring_view(text));
        decltype(runs) styles;
        auto highlights = block.TextHighlighters();
        highlights.Clear();
        for (int32_t at = 0, end = int32_t(text.size()); at < end;)
        {
            auto range = doc.GetRange(at, at + 1);
            range.Expand(UI::Text::TextRangeUnit::CharacterFormat);
            auto next = std::clamp(range.EndPosition(), at + 1, end);
            auto font = range.CharacterFormat();
            Documents::Run run;
            if (auto family = font.Name(); !family.empty()) run.FontFamily(Media::FontFamily(family));
            if (auto size = font.Size(); size > 0) run.FontSize(size * 96. / 72.);
            if (auto weight = font.Weight(); weight > 0 && weight <= 999) run.FontWeight({ uint16_t(weight) });
            else if (font.Bold() == Effect::On) run.FontWeight({ 700 });
            if (font.Italic() == Effect::On) run.FontStyle(winrt::Windows::UI::Text::FontStyle::Italic);
            if (int(font.FontStretch()) > 0) run.FontStretch(font.FontStretch());
            auto decorations = Decorations::None;
            auto line = font.Underline();
            if (line != UI::Text::UnderlineType::None && line != UI::Text::UnderlineType::Undefined)
                decorations |= Decorations::Underline;
            if (font.Strikethrough() == Effect::On) decorations |= Decorations::Strikethrough;
            run.TextDecorations(decorations);
            if (auto ink = font.ForegroundColor(); ink.A) run.Foreground(Media::SolidColorBrush(ink));
            if (auto paper = font.BackgroundColor(); paper.A)
            {
                Documents::TextHighlighter mark;
                mark.Background(Media::SolidColorBrush(paper));
                mark.Ranges().Append({ at, next - at });
                highlights.Append(mark);
            }
            auto style = std::make_unique<mux::runtime::tracker_ref<Documents::Run>>(tracking);
            style->set(run);
            styles.push_back(std::move(style));
            content.sections.push_back({ make_weak(run.as<Documents::TextElement>()), { uint32_t(at), uint32_t(next - at) } });
            at = next;
        }
        runs = std::move(styles);
        get_self<TextBlock>(block)->display(std::move(content));
    }

    RichEditBox::Size RichEditBox::ArrangeOverride(Size const& size)
    {
        auto result = Control::ArrangeOverride(size);
        configure_document(&WidthDescriptor);
        return result;
    }

    void RichEditBox::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        focused = true;
        if (args.OriginalSource() == self())
            if (auto view = editor()) view.Focus(FocusState());
        update_state(true);
    }

    void RichEditBox::OnLostFocus(Xaml::RoutedEventArgs const& args)
    {
        if (text_entry::focus_moved_within(*this, args)) return;
        focused = false;
        update_state(true);
    }

    void RichEditBox::changing_root(bool live)
    {
        if (!live) focused = pointerOver = false;
        Control::changing_root(live);
        configure_document(&WidthDescriptor);
    }

    void RichEditBox::OnPointerEntered(PointerArgs const&) { pointerOver = true; update_state(true); }
    void RichEditBox::OnPointerExited(PointerArgs const&) { pointerOver = false; update_state(true); }
    void RichEditBox::update_state(bool transitions)
    {
        if (!Template()) return;
        go_to_state(!IsEnabled() ? L"Disabled" : focused ? L"Focused" : pointerOver ? L"PointerOver" : L"Normal", transitions);
#ifdef MUX_PRERELEASE
        go_to_state(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ? L"LeftHeader" : L"TopHeader", transitions);
#endif
    }
}
