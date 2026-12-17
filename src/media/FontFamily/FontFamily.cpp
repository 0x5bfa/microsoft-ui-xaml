// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_STARTUP)
    hstring FontFamily::default_name()
    {
        using namespace winrt::Windows::Globalization;
        hstring language{ L"en-US" };
        try
        {
            auto languages = ApplicationLanguages::Languages();
            if (languages.Size()) language = languages.GetAt(0);
        }
        catch (hresult_error const&) { /* No application language context. */ }
        if (language == L"ja" || language == L"ja-JP" || language == L"ko" || language == L"ko-KR")
            return Fonts::LanguageFontGroup(language).UITextFont().FontFamily();

        wchar_t scripts[6]{};
        bool latin = GetLocaleInfoEx(language.c_str(), LOCALE_SSCRIPTS, scripts, ARRAYSIZE(scripts)) &&
            CompareStringOrdinal(scripts, -1, L"Latn;", -1, TRUE) == CSTR_EQUAL;
        return latin ? L"Segoe UI Variable" : L"Segoe UI";
    }
#else
#include "Media.FontFamily.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    FontFamily::FontFamily(hstring const& family) : name(family == L"XamlAutoFontFamily" ? default_name() : family) {}

    Media::FontFamily FontFamily::XamlAutoFontFamily() { return Media::FontFamily(L"XamlAutoFontFamily"); }

    hstring FontFamily::Source() const { return name; }
}
#endif
