// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextCommandBarFlyout/TextCommandBarFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBarButton/AppBarButton.mux.h"
#include <winrt/Microsoft.UI.Text.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Kind = Input::StandardUICommandKind;
        using Format = Controls::DisabledFormattingAccelerators;
        using Effect = UI::Text::FormatEffect;
        using Underline = UI::Text::UnderlineType;

        bool active(UI::Text::ITextCharacterFormat const& font, Format style)
        {
            if (style == Format::Bold) return font.Bold() == Effect::On;
            if (style == Format::Italic) return font.Italic() == Effect::On;
            auto underline = font.Underline();
            return underline != Underline::None && underline != Underline::Undefined;
        }

        Controls::AppBarToggleButton toggle(Controls::RichEditBox const& box, Format style, Controls::Symbol symbol,
            hstring const& name, hstring const& description, hstring const& shortcut)
        {
            Controls::AppBarToggleButton button;
            button.Icon(Controls::SymbolIcon(symbol));
            button.Label(bar_resource(L"TextCommandLabel" + name, name));
            auto help = bar_resource(L"TextCommandDescription" + name, description);
            Automation::AutomationProperties::SetHelpText(button, help);
            Controls::ToolTipService::SetToolTip(button, box_value(help));
            auto key = bar_resource(L"TextCommandKeyboardAcceleratorKey" + name, shortcut);
            if (!key.empty() && key[0] >= L'A' && key[0] <= L'Z')
            {
                Input::KeyboardAccelerator accelerator;
                accelerator.Key(static_cast<winrt::Windows::System::VirtualKey>(key[0]));
                accelerator.Modifiers(winrt::Windows::System::VirtualKeyModifiers::Control);
                button.KeyboardAccelerators().Append(accelerator);
            }
            button.IsChecked(active(box.Document().Selection().CharacterFormat(), style));
            auto changed = [target = make_weak(box), style](auto const&, auto const&)
            {
                auto editor = target.get();
                if (!editor || editor.IsReadOnly() || (editor.DisabledFormattingAccelerators() & style) != Format::None) return;
                auto font = editor.Document().Selection().CharacterFormat();
                auto on = active(font, style);
                if (style == Format::Bold) font.Bold(on ? Effect::Off : Effect::On);
                else if (style == Format::Italic) font.Italic(on ? Effect::Off : Effect::On);
                else font.Underline(on ? Underline::None : Underline::Single);
            };
            button.Checked(changed);
            button.Unchecked(changed);
            return button;
        }
    }

    TextCommandBarFlyout::TextCommandBarFlyout()
    {
        Opening([this](auto const&, auto const&) { populate(); });
        Opened([this](auto const&, auto const&)
        {
            if (!PrimaryCommands().Size() && !SecondaryCommands().Size())
            {
                Hide();
                return;
            }
            if (auto button = proofingButton.get())
                if (auto queue = DispatcherQueue())
                    queue.TryEnqueue([weak = get_weak(), expected = proofingButton]
                    {
                        auto owner = weak.get();
                        auto button = expected.get();
                        if (owner && button && owner->IsOpen() && owner->proofingButton.get() == button && button.XamlRoot())
                            get_self<AppBarButton>(button)->invoke();
                    });
        });
    }

    void TextCommandBarFlyout::watch(Controls::MenuFlyoutItemBase const& item)
    {
        if (auto action = item.try_as<Controls::MenuFlyoutItem>())
            proofingClicks.push_back(action.Click(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->Hide();
            }));
        else if (auto menu = item.try_as<Controls::MenuFlyoutSubItem>())
            for (auto const& child : menu.Items()) watch(child);
    }

    void TextCommandBarFlyout::add_proofing(Primitives::FlyoutBase const& flyout)
    {
        if (!flyout) return;
        if (auto menu = flyout.try_as<Controls::MenuFlyout>())
        {
            if (!menu.Items().Size()) return;
            for (auto const& item : menu.Items()) watch(item);
        }
        Controls::AppBarButton button;
        button.Label(bar_resource(L"ProofingMenuItemLabel", L"Proofing"));
        button.Flyout(flyout);
        proofingButton = button;
        SecondaryCommands().Append(button);
    }

    void TextCommandBarFlyout::dismissed()
    {
        proofingButton = {};
        proofingClicks.clear();
        CommandBarFlyout::dismissed();
    }

    void TextCommandBarFlyout::populate()
    {
        proofingButton = {};
        proofingClicks.clear();
        auto primary = PrimaryCommands();
        auto secondary = SecondaryCommands();
        primary.Clear();
        secondary.Clear();

        // Secondary commands may close the presenter before ExecuteRequested.
        // Keep the original target weakly, independent of FlyoutBase.Target.
        auto add = [weak = get_weak(), primary, secondary, preferPrimary = InputDevicePrefersPrimaryCommands()]
            (Kind kind, auto const& control, auto execute)
        {
            bool refresh = preferPrimary && (kind == Kind::Cut || kind == Kind::Copy || kind == Kind::Paste);
            Input::StandardUICommand command(kind);
            if (kind == Kind::SelectAll) command.IconSource(nullptr);
            command.ExecuteRequested([weak, target = make_weak(control), execute, refresh](auto const&, auto const&)
            {
                auto value = target.get();
                if (!value) return;
                try { execute(value); }
                catch (hresult_error const& e)
                {
                    auto code = static_cast<uint32_t>(e.code().value);
                    if (code < uint32_t(CLIPBRD_E_FIRST) || code > uint32_t(CLIPBRD_E_LAST)) throw;
                }
                if (refresh)
                    if (auto owner = weak.get(); owner && owner->IsOpen()) owner->populate();
            });
            Controls::AppBarButton button;
            button.Command(command);
            (refresh ? primary : secondary).Append(button);
        };
        auto target = Target();
        if (auto box = target.try_as<Controls::TextBox>())
        {
            add_proofing(box.ProofingMenuFlyout());
            bool editable = !box.IsReadOnly();
            if (editable && box.SelectionLength()) add(Kind::Cut, box, [](auto const& v) { v.CutSelectionToClipboard(); });
            if (box.SelectionLength()) add(Kind::Copy, box, [](auto const& v) { v.CopySelectionToClipboard(); });
            if (editable && box.CanPasteClipboardContent()) add(Kind::Paste, box, [](auto const& v) { v.PasteFromClipboard(); });
            if (editable && box.CanUndo()) add(Kind::Undo, box, [](auto const& v) { v.Undo(); });
            if (editable && box.CanRedo()) add(Kind::Redo, box, [](auto const& v) { v.Redo(); });
            if (!box.Text().empty()) add(Kind::SelectAll, box, [](auto const& v) { v.SelectAll(); });
        }
        else if (auto editor = target.try_as<Controls::RichEditBox>())
        {
            add_proofing(editor.ProofingMenuFlyout());
            auto doc = editor.Document();
            auto selection = doc.Selection();
            bool editable = !editor.IsReadOnly();
            bool copy = doc.CanCopy() && selection.Length() != 0;
            if (editable && copy) add(Kind::Cut, editor, [](auto const& v) { v.Document().Selection().Cut(); });
            if (copy) add(Kind::Copy, editor, [](auto const& v) { v.Document().Selection().Copy(); });
            if (editable)
            {
                if (selection.CanPaste(0)) add(Kind::Paste, editor, [](auto const& v) { v.Document().Selection().Paste(0); });
                auto disabled = editor.DisabledFormattingAccelerators();
                if ((disabled & Format::Bold) == Format::None)
                    primary.Append(toggle(editor, Format::Bold, Symbol::Bold, L"Bold", L"Bold the selected text", L"B"));
                if ((disabled & Format::Italic) == Format::None)
                    primary.Append(toggle(editor, Format::Italic, Symbol::Italic, L"Italic", L"Italicize the selected text", L"I"));
                if ((disabled & Format::Underline) == Format::None)
                    primary.Append(toggle(editor, Format::Underline, Symbol::Underline, L"Underline", L"Underline the selected text", L"U"));
                if (doc.CanUndo()) add(Kind::Undo, editor, [](auto const& v) { v.Document().Undo(); });
                if (doc.CanRedo()) add(Kind::Redo, editor, [](auto const& v) { v.Document().Redo(); });
            }
            hstring text;
            doc.GetText(UI::Text::TextGetOptions::None, text);
            if (!text.empty()) add(Kind::SelectAll, editor, [](auto const& v) { v.Document().Selection().Expand(UI::Text::TextRangeUnit::Story); });
        }
        else if (auto password = target.try_as<Controls::PasswordBox>())
        {
            if (password.CanPasteClipboardContent()) add(Kind::Paste, password, [](auto const& v) { v.PasteFromClipboard(); });
            if (!password.Password().empty()) add(Kind::SelectAll, password, [](auto const& v) { v.SelectAll(); });
        }
        else if (auto text = target.try_as<Controls::TextBlock>())
        {
            if (!text.SelectedText().empty()) add(Kind::Copy, text, [](auto const& v) { v.CopySelectionToClipboard(); });
            if (!text.Text().empty()) add(Kind::SelectAll, text, [](auto const& v) { v.SelectAll(); });
        }
        else
        {
            auto rich = target.try_as<Controls::RichTextBlock>();
            if (auto overflow = target.try_as<Controls::RichTextBlockOverflow>()) rich = overflow.ContentSource();
            if (!rich) return;
            if (!rich.SelectedText().empty()) add(Kind::Copy, rich, [](auto const& v) { v.CopySelectionToClipboard(); });
            if (rich.Blocks().Size()) add(Kind::SelectAll, rich, [](auto const& v) { v.SelectAll(); });
        }
    }
}
