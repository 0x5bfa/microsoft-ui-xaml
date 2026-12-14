// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextBox.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationControl.h"
#include <dwrite.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBox : validation::InputControl<Controls::TextBox,
        generated::TextBoxT<TextBox, Controls::IInputValidationControl, Controls::IInputValidationControl2>, 483, 2324>
    {
        ~TextBox();
        using Point = winrt::Windows::Foundation::Point;
        using Strings = winrt::Windows::Foundation::Collections::IVectorView<hstring>;
        using PointerArgs = Input::PointerRoutedEventArgs;
        static auto DefaultTextWrapping() { return Xaml::TextWrapping::NoWrap; }
        static auto DefaultTextAlignment() { return Xaml::TextAlignment::Left; }
        static auto DefaultHorizontalTextAlignment() { return Xaml::TextAlignment::Left; }
        static auto DefaultTextReadingOrder() { return Xaml::TextReadingOrder::DetectFromContent; }
        static bool DefaultIsSpellCheckEnabled() { return true; }
        static bool DefaultIsTextPredictionEnabled() { return true; }
        static bool DefaultIsColorFontEnabled() { return true; }

        using ValidationBase::Text;
        void Text(hstring const&);
        hstring SelectedText();
        void SelectedText(hstring const&);
        int32_t SelectionStart() { tracking.check_thread(); return std::min(anchor, caret); }
        int32_t SelectionLength() { tracking.check_thread(); return std::abs(caret - anchor); }
        void SelectionStart(int32_t value) { Select(value, SelectionLength()); }
        void SelectionLength(int32_t value) { Select(SelectionStart(), value); }
        void Select(int32_t, int32_t);
        void SelectAll() { Select(0, int32_t(Text().size())); }
        Rect GetRectFromCharacterIndex(int32_t, bool);
        winrt::Windows::Foundation::IAsyncOperation<Strings> GetLinguisticAlternativesAsync();
        void Undo();
        void Redo();
        void ClearUndoRedoHistory();
        bool CanPasteClipboardContent();
        Object initial(Property const&) override;
        Primitives::FlyoutBase ProofingMenuFlyout();
        void PasteFromClipboard();
        void CopySelectionToClipboard();
        void CutSelectionToClipboard();

        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        Size ArrangeOverride(Size const&) override;
        void update_state(bool) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnCharacterReceived(Input::CharacterReceivedRoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerEntered(PointerArgs const&) override;
        void OnPointerExited(PointerArgs const&) override;
        void changing_root(bool) override;
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerMoved(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const&) override;
        void OnPointerCaptureLost(PointerArgs const&) override;
        void OnPointerCanceled(PointerArgs const& args) override { OnPointerCaptureLost(args); }
        void OnDoubleTapped(Input::DoubleTappedRoutedEventArgs const&) override;
        void OnRightTapped(Input::RightTappedRoutedEventArgs const&) override;
        int32_t hit(Point);
        Rect character(int32_t, bool);
        Peer OnCreateAutomationPeer() override;
        void scroll_range(int32_t, bool);
        void context_menu(Point);
        int32_t insertion_point() const { return caret; }
        std::optional<std::pair<int32_t, int32_t>> composition_range(bool target);

        // PasswordBox owns the value. The editor, clipboard commands and history see only the mask.
        struct ProtectedInput
        {
            std::function<void(int32_t, int32_t, std::wstring_view)> replace;
            std::function<hstring()> read;
            bool revealed{};
            float offset{};
        };
        std::shared_ptr<ProtectedInput> protectedInput;
        // A RichEditBox supplies the backing store and formatting. Reuse this
        // view's hit testing, caret, IME, proofing and text input constraints.
        struct RichInput
        {
            weak_ref<Controls::RichEditBox> owner;
            std::function<void(int32_t, int32_t, std::wstring_view)> replace;
            std::function<bool(int32_t, int32_t)> select;
            std::function<void(Controls::TextBlock const&)> format;
            bool dirty{ true };
        };
        std::shared_ptr<RichInput> richInput;
        void refresh_rich_text() { if (richInput) { richInput->dirty = true; refresh(); } }
        void reveal_password(bool);
        void paint(Surface&, Rect const&, double) override;

    private:
        com_ptr<IDWriteTextLayout> password_layout();
        struct State { hstring text; int32_t anchor{}, caret{}; };
        enum class Action { Assign, Replace, Undo, Redo, Compose };
        struct Edit { Action action; int32_t anchor, caret; };
        void apply(State const&, Action);
        bool allow_text(hstring const&);
        void select(int32_t, int32_t);
        void replace(int32_t, int32_t, std::wstring_view, bool);
        void history_changed();
        void copy(bool);
        void populate_proofing(Controls::MenuFlyout const&);
        void refresh();
        void refresh_selection();
        void move_caret();
        void blink(bool);
        void attach_input();
        void detach_input() noexcept;
        void position_ime();
        void input_scope();
        void start_composition();
        void compose(hstring const&, int32_t, bool);
        void end_composition();
        void candidate_changed(bool);
        bool input_message(UINT, WPARAM, LPARAM);
        static LRESULT CALLBACK input_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR) noexcept;
        Controls::TextBlock display();
        int32_t anchor{}, caret{};
        wchar_t surrogate{};
        bool reverting{}, canceled{}, reveal{}, changing{}, selecting{};
        bool pointerOver{};
        UI::Dispatching::DispatcherQueueTimer blinkTimer{ nullptr };
        std::optional<uint32_t> pointer;
        std::optional<Edit> edit;
        HWND inputWindow{};
        std::optional<State> composition;
        int32_t compositionStart{}, compositionLength{};
        Rect candidateBounds{};
        std::vector<State> undo, redo;
        mux::runtime::tracker_ref<Controls::TextBlock> presenter{ tracking };
        mux::runtime::tracker_ref<Controls::MenuFlyout> proofingMenu{ tracking };
        struct Proofing;
        std::shared_ptr<Proofing> proofing;
        bool proofingValid{};
        weak_ref<Controls::ScrollViewer> scroller;
        weak_ref<Controls::Border> cursor;
        weak_ref<Controls::TextBlock> placeholder;
        weak_ref<Controls::StackPanel> stack;
        weak_ref<Controls::Primitives::ButtonBase> clearButton;
        event_token clearClick{};
    };
}
