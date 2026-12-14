// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBoxSelectionChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBoxTextChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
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

    namespace
    {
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
}
