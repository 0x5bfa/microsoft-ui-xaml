// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.mux.h"
#include "ColorPaletteResources.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ColorPaletteResources : ColorPaletteResourcesT<ColorPaletteResources, ResourceDictionary>
    {
        using Value = winrt::Windows::Foundation::IReference<winrt::Windows::UI::Color>;

        // Properties and explicit entries share the same local resource. A
        // merged dictionary must never supply a missing palette property.
#define MUX_PALETTE_PROPERTY(Name, KeyName) \
        Value Name() { return lookup_local(Key{ KeyName }).try_as<Value>(); } \
        void Name(Value const& value) { set_color(KeyName, value); }

        MUX_PALETTE_PROPERTY(AltHigh, L"SystemAltHighColor")
        MUX_PALETTE_PROPERTY(AltLow, L"SystemAltLowColor")
        MUX_PALETTE_PROPERTY(AltMedium, L"SystemAltMediumColor")
        MUX_PALETTE_PROPERTY(AltMediumHigh, L"SystemAltMediumHighColor")
        MUX_PALETTE_PROPERTY(AltMediumLow, L"SystemAltMediumLowColor")
        MUX_PALETTE_PROPERTY(BaseHigh, L"SystemBaseHighColor")
        MUX_PALETTE_PROPERTY(BaseLow, L"SystemBaseLowColor")
        MUX_PALETTE_PROPERTY(BaseMedium, L"SystemBaseMediumColor")
        MUX_PALETTE_PROPERTY(BaseMediumHigh, L"SystemBaseMediumHighColor")
        MUX_PALETTE_PROPERTY(BaseMediumLow, L"SystemBaseMediumLowColor")
        MUX_PALETTE_PROPERTY(ChromeAltLow, L"SystemChromeAltLowColor")
        MUX_PALETTE_PROPERTY(ChromeBlackHigh, L"SystemChromeBlackHighColor")
        MUX_PALETTE_PROPERTY(ChromeBlackLow, L"SystemChromeBlackLowColor")
        MUX_PALETTE_PROPERTY(ChromeBlackMediumLow, L"SystemChromeBlackMediumLowColor")
        MUX_PALETTE_PROPERTY(ChromeBlackMedium, L"SystemChromeBlackMediumColor")
        MUX_PALETTE_PROPERTY(ChromeDisabledHigh, L"SystemChromeDisabledHighColor")
        MUX_PALETTE_PROPERTY(ChromeDisabledLow, L"SystemChromeDisabledLowColor")
        MUX_PALETTE_PROPERTY(ChromeHigh, L"SystemChromeHighColor")
        MUX_PALETTE_PROPERTY(ChromeLow, L"SystemChromeLowColor")
        MUX_PALETTE_PROPERTY(ChromeMedium, L"SystemChromeMediumColor")
        MUX_PALETTE_PROPERTY(ChromeMediumLow, L"SystemChromeMediumLowColor")
        MUX_PALETTE_PROPERTY(ChromeWhite, L"SystemChromeWhiteColor")
        MUX_PALETTE_PROPERTY(ChromeGray, L"SystemChromeGrayColor")
        MUX_PALETTE_PROPERTY(ListLow, L"SystemListLowColor")
        MUX_PALETTE_PROPERTY(ListMedium, L"SystemListMediumColor")
        MUX_PALETTE_PROPERTY(ErrorText, L"SystemErrorTextColor")
        MUX_PALETTE_PROPERTY(Accent, L"SystemAccentColor")
#undef MUX_PALETTE_PROPERTY

    private:
        void set_color(hstring const& name, Value const& value)
        {
            auto key = box_value(name);
            if (value) Insert(key, value);
            else if (items.contains(Key{ name }) || deferred.contains(Key{ name })) Remove(key);
        }
    };
}
