// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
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

#define WINUI_XAML_FROM_TEXTBOXPROOFING
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.cpp"
#undef WINUI_XAML_FROM_TEXTBOXPROOFING
}
