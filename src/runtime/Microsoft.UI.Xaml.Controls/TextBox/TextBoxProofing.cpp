// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include <spellcheck.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBox::Proofing
    {
        hstring language;
        com_ptr<ISpellChecker> checker;
        std::optional<std::pair<hstring, ULONG>> ignored;

        explicit Proofing(hstring const& tag) : language(tag)
        {
            com_ptr<ISpellCheckerFactory> factory;
            if (FAILED(CoCreateInstance(__uuidof(SpellCheckerFactory), nullptr, CLSCTX_INPROC_SERVER,
                __uuidof(ISpellCheckerFactory), factory.put_void()))) return;
            wchar_t locale[LOCALE_NAME_MAX_LENGTH]{};
            if (language.empty() || FAILED(factory->CreateSpellChecker(language.c_str(), checker.put())))
            {
                if (GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH))
                    factory->CreateSpellChecker(locale, checker.put());
            }
        }
    };

    TextBox::Object TextBox::initial(Property const& key)
    {
        if (&key == &ProofingMenuFlyoutDescriptor) return ProofingMenuFlyout();
        if (&key == &IsSpellCheckEnabledDescriptor || &key == &IsTextPredictionEnabledDescriptor)
        {
            if (auto scope = InputScope())
            {
                auto names = scope.Names();
                if (names && names.Size() && names.GetAt(0).NameValue() == Input::InputScopeNameValue::PersonalFullName)
                    return box_value(false);
            }
        }
        return ValidationBase::initial(key);
    }

    Primitives::FlyoutBase TextBox::ProofingMenuFlyout()
    {
        tracking.check_thread();
        auto menu = proofingMenu.get();
        if (!menu)
        {
            menu = Controls::MenuFlyout{};
            proofingMenu.set(menu);
        }
        if (!proofingValid)
        {
            menu.Items().Clear();
            if (IsSpellCheckEnabled() && FocusState() != Xaml::FocusState::Unfocused && !IsReadOnly())
                populate_proofing(menu);
            proofingValid = true;
        }
        return menu;
    }

    void TextBox::populate_proofing(Controls::MenuFlyout const& menu)
    {
        auto value = Text();
        if (value.empty() || composition) return;
        auto language = Language();
        if (!proofing || proofing->language != language) proofing = std::make_shared<Proofing>(language);
        auto checker = proofing->checker;
        if (!checker) return;
        com_ptr<IEnumSpellingError> errors;
        if (FAILED(checker->Check(value.c_str(), errors.put())) || !errors) return;
        auto position = ULONG(SelectionStart());
        for (;;)
        {
            com_ptr<ISpellingError> error;
            if (errors->Next(error.put()) != S_OK || !error) return;
            ULONG start{}, length{};
            CORRECTIVE_ACTION action{};
            if (FAILED(error->get_StartIndex(&start)) || FAILED(error->get_Length(&length)) ||
                FAILED(error->get_CorrectiveAction(&action))) continue;
            if (start > position) return;
            if (start > value.size() || length > value.size() - start || position > start + length ||
                action == CORRECTIVE_ACTION_NONE) continue;
            if (proofing->ignored && proofing->ignored->first == value && proofing->ignored->second == start) return;

            auto word = hstring(std::wstring_view(value).substr(start, length));
            auto item = [&](hstring const& label, auto command)
            {
                Controls::MenuFlyoutItem option;
                option.Text(label);
                option.Click([weak = get_weak(), value, command](auto const&, auto const&)
                {
                    if (auto owner = weak.get(); owner && owner->Text() == value && !owner->IsReadOnly())
                    {
                        owner->proofingValid = false;
                        command(*owner);
                    }
                });
                menu.Items().Append(option);
            };
            auto suggest = [&](wchar_t* raw)
            {
                std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> text(raw, CoTaskMemFree);
                if (!raw) return;
                hstring suggestion(raw);
                item(suggestion, [start, length, suggestion](TextBox& owner)
                {
                    owner.replace(int32_t(start), int32_t(length), suggestion, true);
                });
            };
            if (action == CORRECTIVE_ACTION_DELETE)
            {
                item(mux::runtime::localized_string(5583, L"Delete repeated word"), [start, length](TextBox& owner)
                {
                    owner.replace(int32_t(start), int32_t(length), {}, true);
                });
                item(mux::runtime::localized_string(5580, L"Ignore"), [value, start](TextBox& owner) { owner.proofing->ignored = std::pair{ value, start }; });
                return;
            }
            if (action == CORRECTIVE_ACTION_REPLACE)
            {
                wchar_t* replacement{};
                if (SUCCEEDED(error->get_Replacement(&replacement))) suggest(replacement);
            }
            else
            {
                com_ptr<IEnumString> suggestions;
                if (SUCCEEDED(checker->Suggest(word.c_str(), suggestions.put())) && suggestions)
                {
                    wchar_t* suggestion{};
                    while (suggestions->Next(1, &suggestion, nullptr) == S_OK) suggest(suggestion);
                }
            }
            if (menu.Items().Size()) menu.Items().Append(Controls::MenuFlyoutSeparator{});
            item(mux::runtime::localized_string(5582, L"Add to dictionary"), [word, checker](TextBox&) { check_hresult(checker->Add(word.c_str())); });
            item(mux::runtime::localized_string(5580, L"Ignore"), [word, checker](TextBox&) { check_hresult(checker->Ignore(word.c_str())); });
            return;
        }
    }
}
