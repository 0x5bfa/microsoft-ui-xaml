// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Input/StandardUICommand/StandardUICommand.h"
#include "xaml/Microsoft.UI.Xaml.Input/XamlUICommand/CommandResources.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    namespace
    {
        using Key = winrt::Windows::System::VirtualKey;
        using Modifier = winrt::Windows::System::VirtualKeyModifiers;

        struct Resource
        {
            UINT id{};
            wchar_t const* fallback{};
            hstring text() const { return mux::runtime::command_string(id, fallback); }
        };

        struct Defaults
        {
            Controls::Symbol symbol;
            Resource label, description;
            Resource shortcut{};
        };

        Defaults defaults_for(Input::StandardUICommandKind kind)
        {
            using Kind = Input::StandardUICommandKind;
            using Symbol = Controls::Symbol;
            switch (kind)
            {
            case Kind::Cut:
                return { Symbol::Cut, { 5528, L"Cut" }, { 5544, L"Remove the selected content and put it on the clipboard" }, { 5560, L"X" } };
            case Kind::Copy:
                return { Symbol::Copy, { 5529, L"Copy" }, { 5545, L"Copy the selected content to the clipboard" }, { 5561, L"C" } };
            case Kind::Paste:
                return { Symbol::Paste, { 5530, L"Paste" }, { 5546, L"Insert the contents of the clipboard at the current location" }, { 5562, L"V" } };
            case Kind::SelectAll:
                return { Symbol::SelectAll, { 5531, L"Select All" }, { 5547, L"Select all content" }, { 5563, L"A" } };
            case Kind::Delete:
                return { Symbol::Delete, { 5532, L"Delete" }, { 5548, L"Delete the selected content" } };
            case Kind::Share:
                return { Symbol::Share, { 5533, L"Share" }, { 5549, L"Share the selected content" } };
            case Kind::Save:
                return { Symbol::Save, { 5534, L"Save" }, { 5550, L"Save your changes" }, { 5564, L"S" } };
            case Kind::Open:
                return { Symbol::OpenFile, { 5535, L"Open" }, { 5551, L"Open" }, { 5565, L"O" } };
            case Kind::Close:
                return { Symbol::Cancel, { 5536, L"Close" }, { 5552, L"Close" }, { 5566, L"W" } };
            case Kind::Pause:
                return { Symbol::Pause, { 5537, L"Pause" }, { 5553, L"Pause" } };
            case Kind::Play:
                return { Symbol::Play, { 5538, L"Play" }, { 5554, L"Play" } };
            case Kind::Stop:
                return { Symbol::Stop, { 5539, L"Stop" }, { 5555, L"Stop" } };
            case Kind::Forward:
                return { Symbol::Forward, { 5540, L"Forward" }, { 5556, L"Go to the next item" } };
            case Kind::Backward:
                return { Symbol::Back, { 5541, L"Backward" }, { 5557, L"Go to the previous item" } };
            case Kind::Undo:
                return { Symbol::Undo, { 5542, L"Undo" }, { 5558, L"Reverse the most recent action" }, { 5567, L"Z" } };
            case Kind::Redo:
                return { Symbol::Redo, { 5543, L"Redo" }, { 5559, L"Repeat the most recently undone action" }, { 5568, L"Y" } };
            default:
                throw hresult_invalid_argument();
            }
        }

        Key shortcut_key(Resource const& resource)
        {
            auto text = resource.text();
            if (text.empty()) return Key::None;
            wchar_t ch = text[0];
            if (ch >= L'a' && ch <= L'z') ch -= L'a' - L'A';
            return ch >= L'A' && ch <= L'Z' ? static_cast<Key>(ch) : Key::None;
        }
    }

    void StandardUICommand::validate_for_tree()
    {
        if (Kind() == Input::StandardUICommandKind::None)
            throw hresult_error(E_FAIL, mux::runtime::command_string(4127,
                L"The property Kind must be set on StandardUICommand before the command can be used."));
    }

    void StandardUICommand::replaced(Property const& key, Object const& old, Object const& next)
    {
        XamlUICommand::replaced(key, old, next);
        if (m_settingDefaults) return;
        if (&key == &KindDescriptor) populate(unbox_value<Input::StandardUICommandKind>(next));
        else if (&key == &LabelDescriptor) m_ownsLabel = false;
        else if (&key == &IconSourceDescriptor) m_ownsIcon = false;
        else if (&key == &DescriptionDescriptor) m_ownsDescription = false;
    }

    void StandardUICommand::populate(Input::StandardUICommandKind kind)
    {
        if (kind == Input::StandardUICommandKind::None) return;
        auto defaults = defaults_for(kind);
        auto key = kind == Input::StandardUICommandKind::Delete ? Key::Delete :
            defaults.shortcut.id ? shortcut_key(defaults.shortcut) : Key::None;

        struct Reset
        {
            bool& setting;
            ~Reset() { setting = false; }
        } reset{ m_settingDefaults };
        m_settingDefaults = true;
        if (m_ownsLabel) Label(defaults.label.text());
        if (m_ownsIcon)
        {
            Controls::SymbolIconSource icon;
            icon.Symbol(defaults.symbol);
            IconSource(icon);
        }
        set_accelerator(key, defaults.shortcut.id && key != Key::None ? Modifier::Control : Modifier::None);
        if (m_ownsDescription) Description(defaults.description.text());
    }

    void StandardUICommand::set_accelerator(Key key, Modifier modifiers)
    {
        if (!m_ownsAccelerator) return;
        auto list = KeyboardAccelerators();
        auto count = list.Size();
        // The app can replace, remove, or edit the previously supplied key.
        // Once that happens, later Kind changes must leave the list alone.
        if (count == 1)
        {
            auto item = list.GetAt(0);
            m_ownsAccelerator = item.Key() == m_previousKey && item.Modifiers() == m_previousModifiers;
        }
        else m_ownsAccelerator = count == 0 && m_previousKey == Key::None;
        if (!m_ownsAccelerator) return;

        list.Clear();
        if (key != Key::None)
        {
            Input::KeyboardAccelerator accelerator;
            accelerator.Key(key);
            accelerator.Modifiers(modifiers);
            list.Append(accelerator);
        }
        m_previousKey = key;
        m_previousModifiers = modifiers;
    }

    StandardUICommand::StandardUICommand(Input::StandardUICommandKind const& kind) { Kind(kind); }
}
