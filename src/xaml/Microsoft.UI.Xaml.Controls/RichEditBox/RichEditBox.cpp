// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_RICHEDITBOXAUTOMATIONPEER)
    RichEditBox::Peer RichEditBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::RichEditBoxAutomationPeer(self().as<Controls::RichEditBox>());
    }
#elif defined(WINUI_XAML_FROM_RICHDOCUMENT)
    RichEditBox::DocumentType RichEditBox::Document()
    {
        tracking.check_thread();
        if (!document)
        {
            document = std::make_shared<DocumentHost>();
            try
            {
                document->site->owner = get_weak();
                configure_document();
                document->start();
                configure_document(&ClipboardCopyFormatDescriptor);
                configure_document(&InputScopeDescriptor);
                document->site->ready = true;
            }
            catch (...) { document.reset(); throw; }
        }
        return document->services.as<DocumentType>();
    }

    void RichEditBox::configure_document(Property const* key)
    {
        auto current = document;
        if (!current) return;
        auto& site = *current->site;
        auto services = current->services;
        site.window = host() ? host()->window : nullptr;
        auto size = input.get();
        auto width = LONG(std::max(1., size ? size.ActualWidth() : ActualWidth()));
        auto height = LONG(std::max(1., size ? size.ActualHeight() : ActualHeight()));
        DWORD flags{};
        if (site.bounds.right != width || site.bounds.bottom != height)
        {
            site.bounds = { 0, 0, width, height };
            flags |= TXTBIT_CLIENTRECTCHANGE;
        }
        if (!key || key == &TextWrappingDescriptor || key == &AcceptsReturnDescriptor || key == &IsReadOnlyDescriptor)
        {
            bool wrap = TextWrapping() == Xaml::TextWrapping::Wrap;
            auto old = site.bits;
            site.bits = TXTBIT_RICHTEXT | TXTBIT_D2DDWRITE | TXTBIT_D2DSUBPIXELLINES | TXTBIT_SAVESELECTION |
                TXTBIT_DISABLEDRAG | (wrap ? TXTBIT_WORDWRAP : 0) | (AcceptsReturn() || wrap ? TXTBIT_MULTILINE : 0) |
                (IsReadOnly() ? TXTBIT_READONLY : 0);
            flags |= old ^ site.bits;
        }
        if (!key || key == &MaxLengthDescriptor)
        {
            site.limit = MaxLength() ? DWORD(MaxLength()) : INFINITE;
            flags |= TXTBIT_MAXLENGTHCHANGE;
        }
        if (!key || key == &FontSizeDescriptor || key == &FontFamilyDescriptor || key == &FontWeightDescriptor ||
            key == &FontStyleDescriptor || key == &ForegroundDescriptor)
        {
            auto& font = site.font;
            font = {};
            font.cbSize = sizeof(font);
            font.dwMask = CFM_FACE | CFM_SIZE | CFM_COLOR | CFM_CHARSET | CFM_BOLD | CFM_ITALIC | CFM_WEIGHT;
            font.yHeight = LONG(std::round((FontSize() > 0 ? FontSize() : 14.) * 15));
            auto family = FontFamily();
            auto name = family ? family.Source() : hstring{};
            wcsncpy_s(font.szFaceName, name.empty() || name == L"XamlAutoFontFamily" ? L"Segoe UI" : name.c_str(), _TRUNCATE);
            font.bCharSet = DEFAULT_CHARSET;
            font.wWeight = FontWeight().Weight;
            if (font.wWeight >= 700) font.dwEffects |= CFE_BOLD;
            if (FontStyle() != winrt::Windows::UI::Text::FontStyle::Normal) font.dwEffects |= CFE_ITALIC;
            if (auto brush = Foreground().try_as<Media::SolidColorBrush>())
            {
                auto color = brush.Color();
                font.crTextColor = RGB(color.R, color.G, color.B);
            }
            else font.dwEffects |= CFE_AUTOCOLOR;
            flags |= TXTBIT_CHARFORMATCHANGE;
        }
        if (!key || key == &TextAlignmentDescriptor || key == &FlowDirectionDescriptor)
        {
            auto& paragraph = site.paragraph;
            paragraph = {};
            paragraph.cbSize = sizeof(paragraph);
            paragraph.dwMask = PFM_ALIGNMENT | PFM_RTLPARA;
            paragraph.wAlignment = TextAlignment() == Xaml::TextAlignment::Center ? PFA_CENTER :
                TextAlignment() == Xaml::TextAlignment::Right ? PFA_RIGHT :
                TextAlignment() == Xaml::TextAlignment::Justify ? PFA_JUSTIFY : PFA_LEFT;
            if (FlowDirection() == Xaml::FlowDirection::RightToLeft) paragraph.wEffects = PFE_RTLPARA;
            flags |= TXTBIT_PARAFORMATCHANGE;
        }
        if (services && flags)
            check_hresult(services->OnTxPropertyBitsChange(flags, (site.bits & flags) |
                (flags & (TXTBIT_CHARFORMATCHANGE | TXTBIT_PARAFORMATCHANGE | TXTBIT_MAXLENGTHCHANGE | TXTBIT_CLIENTRECTCHANGE))));
        if (services && key == &ClipboardCopyFormatDescriptor)
        {
            auto options = current->send(EM_GETLANGOPTIONS);
            current->send(EM_SETLANGOPTIONS, 0, ClipboardCopyFormat() == RichEditClipboardFormat::PlainText ?
                options | copyPlainText : options & ~copyPlainText);
        }
        if (services && key == &InputScopeDescriptor)
        {
            std::vector<::InputScope> scopes;
            if (auto scope = InputScope())
                if (auto names = scope.Names())
                    for (auto const& name : names) scopes.push_back(static_cast<::InputScope>(name.NameValue()));
            bool url = !scopes.empty() && scopes.front() == IS_URL;
            current->send(EM_AUTOURLDETECT, url ? disableAutoFormat | AURL_ENABLEURL | AURL_ENABLEEAURLS : 0);
            current->send(setInputScopes, scopes.size(), reinterpret_cast<LPARAM>(scopes.data()));
        }
    }

    bool RichEditBox::clipboard(uint32_t message)
    {
        auto sender = self().as<Controls::RichEditBox>();
        if (message == WM_PASTE)
        {
            auto args = make<TextControlPasteEventArgs>();
            raise<Controls::TextControlPasteEventHandler>(L"Microsoft.UI.Xaml.Controls.RichEditBox.Paste", sender, args);
            return args.Handled();
        }
        if (message == WM_CUT)
        {
            auto args = make<TextControlCuttingToClipboardEventArgs>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Controls::TextControlCuttingToClipboardEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.RichEditBox.CuttingToClipboard", sender, args);
            return args.Handled();
        }
        auto args = make<TextControlCopyingToClipboardEventArgs>();
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Controls::TextControlCopyingToClipboardEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.RichEditBox.CopyingToClipboard", sender, args);
        return args.Handled();
    }
#elif defined(WINUI_XAML_FROM_RICHEDITVIEW)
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
#else
#include "xaml/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBoxSelectionChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBoxTextChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include <winrt/Windows.Data.Text.h>
#include <winrt/Windows.Globalization.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        template<class Args>
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Args>;

        Xaml::RoutedEventArgs routed(Xaml::UIElement const& sender)
        {
            auto args = make_self<Xaml::implementation::RoutedEventArgs>();
            args->original.set(sender);
            return args.as<Xaml::RoutedEventArgs>();
        }

        using Alternatives = winrt::Windows::Foundation::IAsyncOperation<RichEditBox::Strings>;
        using AsyncStatus = winrt::Windows::Foundation::AsyncStatus;

        Alternatives candidates(hstring const& value)
        {
            using namespace winrt::Windows::Data::Text;
            auto language = winrt::Windows::Globalization::Language::CurrentInputMethodLanguageTag();
            TextPredictionGenerator prediction(language);
            auto resolved = prediction.ResolvedLanguage();
            // Simplified Chinese prefers conversion, even if a predictor exists.
            if (resolved == L"und" || LANGIDFROMLCID(LocaleNameToLCID(resolved.c_str(), 0)) ==
                MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED))
            {
                TextConversionGenerator conversion(language);
                if (conversion.ResolvedLanguage() == L"und" || conversion.LanguageAvailableButNotInstalled()) return nullptr;
                return conversion.GetCandidatesAsync(value);
            }
            if (prediction.LanguageAvailableButNotInstalled()) return nullptr;
            return prediction.GetCandidatesAsync(value);
        }

        Alternatives contextual_alternatives(hstring text, uint32_t first, uint32_t count)
        {
            auto result = single_threaded_vector<hstring>();
            if (count && text.size() <= 500 && first <= text.size() && count <= text.size() - first)
            {
                std::wstring_view value{ text };
                if (auto request = candidates(hstring(value.substr(first, count))))
                {
                    RichEditBox::Strings options{ nullptr };
                    try { options = co_await request; }
                    catch (hresult_error const&) { co_return result.GetView(); }
                    auto prefix = hstring(value.substr(0, first));
                    auto suffix = hstring(value.substr(first + count));
                    for (auto const& option : options) result.Append(prefix + option + suffix);
                }
            }
            co_return result.GetView();
        }

        // The public operation has a unique ID and rejects access after Close.
        // Neither the async request nor its completion retains the control.
        struct AlternativesOperation : implements<AlternativesOperation, Alternatives, winrt::Windows::Foundation::IAsyncInfo>
        {
            using Completion = winrt::Windows::Foundation::AsyncOperationCompletedHandler<RichEditBox::Strings>;
            explicit AlternativesOperation(Alternatives const& request) : operation(request) {}

            hstring GetRuntimeClassName() const { return hstring(name_of<Alternatives>()); }
            uint32_t Id() const { check_open(); return id; }
            AsyncStatus Status() const { check_open(); return operation.Status(); }
            hresult ErrorCode() const { check_open(); return operation.ErrorCode(); }
            RichEditBox::Strings GetResults() { check_open(); return operation.GetResults(); }
            void Cancel() { check_open(); operation.Cancel(); }
            void Close()
            {
                if (operation.Status() == AsyncStatus::Started) throw hresult_illegal_method_call();
                closed = true;
            }

            Completion Completed()
            {
                slim_lock_guard guard(lock);
                check_open();
                return completion;
            }

            void Completed(Completion const& handler)
            {
                {
                    slim_lock_guard guard(lock);
                    check_open();
                    if (assigned) throw hresult_illegal_delegate_assignment();
                    completion = handler;
                    assigned = true;
                }
                operation.Completed([self = get_strong()](auto const&, AsyncStatus status)
                {
                    Completion callback{ nullptr };
                    {
                        slim_lock_guard guard(self->lock);
                        callback = std::exchange(self->completion, nullptr);
                    }
                    if (callback) callback(self.as<Alternatives>(), status);
                });
            }

        private:
            void check_open() const { if (closed) throw hresult_illegal_method_call(); }
            inline static std::atomic<uint32_t> nextId{};
            uint32_t const id{ ++nextId };
            Alternatives const operation;
            slim_mutex lock;
            Completion completion{ nullptr };
            bool assigned{};
            std::atomic_bool closed{};
        };
    }

    RichEditBox::Object RichEditBox::initial(Property const& property)
    {
        if (&property == &ProofingMenuFlyoutDescriptor) return ProofingMenuFlyout();
        if (&property == &IsSpellCheckEnabledDescriptor || &property == &IsTextPredictionEnabledDescriptor)
        {
            if (auto scope = InputScope())
                if (auto names = scope.Names(); names && names.Size() &&
                    names.GetAt(0).NameValue() == Input::InputScopeNameValue::PersonalFullName)
                    return box_value(false);
        }
        return ValidationBase::initial(property);
    }

    void RichEditBox::replacing(Property const& property, Object const& old, Object const& next)
    {
        Control::replacing(property, old, next);
        if (&property == &MaxLengthDescriptor && unbox_value<int32_t>(next) < 0) throw hresult_invalid_argument();
        if (&property == &TextWrappingDescriptor && unbox_value<Xaml::TextWrapping>(next) == Xaml::TextWrapping::WrapWholeWords)
            throw hresult_invalid_argument();
    }

    void RichEditBox::replaced(Property const& property, Object const& old, Object const& next)
    {
        ValidationBase::replaced(property, old, next);
        if (&property == &TextAlignmentDescriptor) update(HorizontalTextAlignmentDescriptor, Source::Local, next);
        else if (&property == &HorizontalTextAlignmentDescriptor) update(TextAlignmentDescriptor, Source::Local, next);
        configure_document(&property);
        if (input.get()) sync_properties();
    }

    hstring RichEditBox::plain_text()
    {
        hstring text;
        Document().GetText(UI::Text::TextGetOptions::None, text);
        // RichEdit always includes the final (non-editable) paragraph mark.
        if (!text.empty() && text[text.size() - 1] == L'\r')
            return hstring(std::wstring_view(text).substr(0, text.size() - 1));
        return text;
    }

    void RichEditBox::notify_text(bool content)
    {
        if (content && !grouping) compositionLength = 0;
        if (content)
            if (auto flyout = SelectionFlyout(); flyout && flyout.IsOpen()) flyout.Hide();
        sync_text();
        auto sender = self().as<Controls::RichEditBox>();
        if (!changing)
        {
            text_entry::Guard guard(changing);
            raise<Handler<Controls::RichEditBoxTextChangingEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.RichEditBox.TextChanging", sender, make<RichEditBoxTextChangingEventArgs>(content));
        }
        queue_event<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.RichEditBox.TextChanged", sender, routed(sender));
        if (content) validate_input();
        if (auto current = peer.get())
            current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::TextPatternOnTextChanged);
    }

    void RichEditBox::notify_selection()
    {
        if (selecting) return;
        text_entry::Guard guard(selecting);
        auto range = Document().Selection();
        auto first = range.StartPosition(), count = range.Length();
        if (count && range.StoryLength() <= 1)
        {
            range.SetRange(0, 0);
            first = count = 0;
        }
        auto sender = self().as<Controls::RichEditBox>();
        auto args = make<RichEditBoxSelectionChangingEventArgs>(first, count);
        raise<Handler<Controls::RichEditBoxSelectionChangingEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.RichEditBox.SelectionChanging", sender, args);
        if (args.Cancel())
        {
            range.SetRange(start, start + length);
            start = range.StartPosition();
            length = range.Length();
            sync_selection();
            return;
        }
        // Handlers can change the range again while SelectionChanging is running.
        start = range.StartPosition();
        length = range.Length();
        if (!editing) sync_selection();
        queue_event<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.RichEditBox.SelectionChanged", sender, routed(sender));
        if (auto current = peer.get())
            current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::TextPatternOnTextSelectionChanged);
    }

    void RichEditBox::sync_selection()
    {
        auto view = input.get();
        if (!view) return;
        text_entry::Guard guard(syncing);
        auto range = Document().Selection();
        if (view.SelectionStart() != range.StartPosition() || view.SelectionLength() != range.Length())
            view.Select(range.StartPosition(), range.Length());
    }

    void RichEditBox::sync_text()
    {
        auto view = input.get();
        if (!view) return;
        text_entry::Guard guard(syncing);
        auto text = plain_text();
        if (view.Text() != text) text_entry::text(view, text);
        else get_self<TextBox>(view)->refresh_rich_text();
        if (!editing) sync_selection();
        hint();
    }

    bool RichEditBox::select(int32_t anchor, int32_t caret)
    {
        if (syncing) return true;
        text_entry::Guard guard(editing);
        auto range = Document().Selection();
        auto low = std::min(anchor, caret), high = std::max(anchor, caret);
        if (range.StartPosition() != low || range.EndPosition() != high) range.SetRange(anchor, caret);
        return range.StartPosition() == low && range.EndPosition() == high;
    }

    void RichEditBox::replace(int32_t first, int32_t count, std::wstring_view value)
    {
        if (IsReadOnly() || !IsEnabled()) return;
        auto doc = Document();
        auto selection = doc.Selection();
        // Typing through the selection preserves the insertion point's formatting.
        // Backspace, delete and spelling corrections can target a different range.
        if (!value.empty() && selection.StartPosition() == first && selection.Length() == count)
            selection.TypeText(hstring(value));
        else
        {
            auto range = doc.GetRange(first, first + count);
            range.SetText(UI::Text::TextSetOptions::CheckTextLimit, hstring(value));
            auto end = range.EndPosition();
            selection.SetRange(end, end);
        }
        sync_selection();
    }

    void RichEditBox::composing(hstring const& next)
    {
        if (syncing) return;
        // IMM replaces the in-progress string in the input view. Keep runs on
        // both sides intact, including on cancellation and reconversion.
        auto previous = plain_text();
        if (next == previous) return;
        uint32_t first{}, tail{};
        auto shared = std::min(previous.size(), next.size());
        while (first < shared && previous[first] == next[first]) ++first;
        if (first && first < shared && IS_LOW_SURROGATE(previous[first])) --first;
        while (tail < shared - first && previous[previous.size() - 1 - tail] == next[next.size() - 1 - tail]) ++tail;
        if (tail && IS_LOW_SURROGATE(previous[previous.size() - tail])) --tail;
        text_entry::Guard guard(editing);
        auto range = Document().GetRange(int32_t(first), int32_t(previous.size() - tail));
        range.SetText(UI::Text::TextSetOptions::CheckTextLimit, hstring(std::wstring_view(next).substr(first, next.size() - first - tail)));
    }

    Primitives::FlyoutBase RichEditBox::ProofingMenuFlyout()
    {
        tracking.check_thread();
        if (auto view = input.get()) return view.ProofingMenuFlyout();
        auto menu = proofing.get();
        if (!menu)
        {
            menu = Controls::MenuFlyout{};
            proofing.set(menu);
        }
        return menu;
    }

    winrt::Windows::Foundation::IAsyncOperation<RichEditBox::Strings> RichEditBox::GetLinguisticAlternativesAsync()
    {
        tracking.check_thread();
        auto text = compositionLength > 0 ? plain_text() : hstring{};
        return make<AlternativesOperation>(contextual_alternatives(text, compositionStart, compositionLength));
    }

    bool RichEditBox::navigate_link(int32_t offset)
    {
        if (auto scope = InputScope())
            if (auto names = scope.Names(); names && names.Size() && names.GetAt(0).NameValue() == Input::InputScopeNameValue::Url)
                return false;
        auto doc = Document();
        auto end = doc.Selection().StoryLength() - 1;
        if (offset < 0 || offset >= end) return false;
        auto range = doc.GetRange(offset, offset + 1);
        auto type = range.CharacterFormat().LinkType();
        if (type == UI::Text::LinkType::NotALink || type == UI::Text::LinkType::Undefined) return false;
        range.Expand(UI::Text::TextRangeUnit::Link);
        auto address = range.Link();
        if (address.empty()) range.GetText(UI::Text::TextGetOptions::None, address);
        std::wstring_view value(address);
        // TOM stores friendly link addresses in quotes, separate from their display text.
        if (value.size() >= 2 && value.front() == L'"' && value.back() == L'"') value = value.substr(1, value.size() - 2);
        if (value.empty()) return false;
        try
        {
            winrt::Windows::Foundation::Uri uri{ hstring(value) };
            winrt::Windows::System::Launcher::LaunchUriAsync(uri);
            return true;
        }
        catch (hresult_invalid_argument const&) { return false; }
    }

    void RichEditBox::OnTapped(Input::TappedRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled() || (!IsReadOnly() && !(GetKeyState(VK_CONTROL) & 0x8000))) return;
        if (auto view = input.get())
            if (navigate_link(get_self<TextBox>(view)->hit(args.GetPosition(view)))) args.Handled(true);
    }

    void RichEditBox::OnPreviewKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = mux::runtime::Key;
        using Format = Controls::DisabledFormattingAccelerators;
        using Effect = UI::Text::FormatEffect;
        using Underline = UI::Text::UnderlineType;
        if (args.Handled() || !IsEnabled() || (GetKeyState(VK_MENU) & 0x8000)) return;
        auto key = args.Key();
        if (key == Key::Enter && !grouping)
        {
            auto selection = Document().Selection();
            if (!selection.Length() && navigate_link(selection.StartPosition())) args.Handled(true);
            return;
        }
        if (IsReadOnly() || !(GetKeyState(VK_CONTROL) & 0x8000)) return;
        if (key == Key::Y || (key == Key::Z && (GetKeyState(VK_SHIFT) & 0x8000)))
        {
            auto doc = Document();
            if (doc.CanRedo()) doc.Redo();
        }
        else if (key == Key::Z)
        {
            auto doc = Document();
            if (doc.CanUndo()) doc.Undo();
        }
        else if (key == Key::B || key == Key::I || key == Key::U)
        {
            auto style = key == Key::B ? Format::Bold : key == Key::I ? Format::Italic : Format::Underline;
            if ((DisabledFormattingAccelerators() & style) != Format::None) return;
            auto font = Document().Selection().CharacterFormat();
            if (style == Format::Bold) font.Bold(font.Bold() == Effect::On ? Effect::Off : Effect::On);
            else if (style == Format::Italic) font.Italic(font.Italic() == Effect::On ? Effect::Off : Effect::On);
            else font.Underline(font.Underline() == Underline::None || font.Underline() == Underline::Undefined ?
                Underline::Single : Underline::None);
        }
        else return;
        args.Handled(true);
    }

    bool RichEditBox::DefaultAcceptsReturn() { return true; }

    bool RichEditBox::DefaultIsSpellCheckEnabled() { return true; }

    bool RichEditBox::DefaultIsTextPredictionEnabled() { return true; }

    bool RichEditBox::DefaultIsColorFontEnabled() { return true; }

    Xaml::TextAlignment RichEditBox::DefaultTextAlignment() { return Xaml::TextAlignment::Left; }

    Xaml::TextAlignment RichEditBox::DefaultHorizontalTextAlignment() { return Xaml::TextAlignment::Left; }

    Xaml::TextWrapping RichEditBox::DefaultTextWrapping() { return Xaml::TextWrapping::NoWrap; }

    Xaml::TextReadingOrder RichEditBox::DefaultTextReadingOrder() { return Xaml::TextReadingOrder::DetectFromContent; }

    RichEditBox::DocumentType RichEditBox::TextDocument() { return Document(); }
}
#endif
