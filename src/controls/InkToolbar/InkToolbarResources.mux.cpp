// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/InkToolbar/InkToolbarResources.h"
#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>

namespace winrt::Microsoft::UI::Xaml::ink
{
    hstring String(std::wstring_view key)
    {
        // Use the packaged language first. Standalone hosts can run without a PRI.
        try
        {
            using Loader = winrt::Microsoft::Windows::ApplicationModel::Resources::ResourceLoader;
            auto text = Loader().GetString(hstring(key));
            if (!text.empty()) return text;
        }
        catch (hresult_error const&) {}

        static constexpr std::pair<std::wstring_view, std::wstring_view> fallback[] = {
            { L"InkToolbarBallpointPenButtonName", L"Ballpoint pen" },
            { L"InkToolbarPencilButtonName", L"Pencil" },
            { L"InkToolbarHighlighterButtonName", L"Highlighter" },
            { L"InkToolbarEraserButtonName", L"Eraser" },
            { L"InkToolbarStencilRulerName", L"Ruler" },
            { L"InkToolbarStencilProtractorName", L"Protractor" },
            { L"InkToolbarToolButtonControlTypeName", L"button" },
            { L"InkToolbarStencilButtonName", L"Measuring tools" },
            { L"InkToolbarStencilButtonNameFormat", L"%1!s!, %2!s!" },
            { L"InkToolbarColorPaletteHelpText", L"Open to choose a color from the palette" },
            { L"InkToolbarToolButtonHelpTextFormat", L"%1!s!, %2!s!" },
            { L"InkToolbarStrokeEraserLabel", L"Stroke eraser" },
            { L"InkToolbarSmallEraserLabel", L"Small eraser" },
            { L"InkToolbarLargeEraserLabel", L"Large eraser" },
            { L"InkToolbarClearAllLabel", L"Erase all ink" },
            { L"InkToolbarPenConfigurationColorsLabel", L"Colors" },
            { L"InkToolbarPenConfigurationSizeLabel", L"Size" },
            { L"InkToolbarNonSolidColorName", L"Custom color" },
            { L"InkToolbarColorRgbFormat", L"RGB %1!u!, %2!u!, %3!u!" },
            { L"InkToolbarColorNameBlack", L"Black" },
            { L"InkToolbarColorNameWhite", L"White" },
            { L"InkToolbarColorNameSilver", L"Silver" },
            { L"InkToolbarColorNameGray", L"Gray" },
            { L"InkToolbarColorNameDarkGray", L"Dark gray" },
            { L"InkToolbarColorNameCharcoal", L"Charcoal" },
            { L"InkToolbarColorNameMagenta", L"Magenta" },
            { L"InkToolbarColorNameRed", L"Red" },
            { L"InkToolbarColorNameRedOrange", L"Red-orange" },
            { L"InkToolbarColorNameOrange", L"Orange" },
            { L"InkToolbarColorNameGold", L"Gold" },
            { L"InkToolbarColorNameYellow", L"Yellow" },
            { L"InkToolbarColorNameGrassGreen", L"Grass green" },
            { L"InkToolbarColorNameGreen", L"Green" },
            { L"InkToolbarColorNameDarkGreen", L"Dark green" },
            { L"InkToolbarColorNameTeal", L"Teal" },
            { L"InkToolbarColorNameBlue", L"Blue" },
            { L"InkToolbarColorNameIndigo", L"Indigo" },
            { L"InkToolbarColorNameViolet", L"Violet" },
            { L"InkToolbarColorNamePurple", L"Purple" },
            { L"InkToolbarColorNameBeige", L"Beige" },
            { L"InkToolbarColorNameLightBrown", L"Light brown" },
            { L"InkToolbarColorNameBrown", L"Brown" },
            { L"InkToolbarColorNameDarkBrown", L"Dark brown" },
            { L"InkToolbarColorNamePastelPink", L"Pastel pink" },
            { L"InkToolbarColorNamePastelOrange", L"Pastel orange" },
            { L"InkToolbarColorNamePastelYellow", L"Pastel yellow" },
            { L"InkToolbarColorNamePastelGreen", L"Pastel green" },
            { L"InkToolbarColorNamePastelBlue", L"Pastel blue" },
            { L"InkToolbarColorNamePastelPurple", L"Pastel purple" },
            { L"InkToolbarColorNameLightBlue", L"Light blue" },
            { L"InkToolbarColorNamePink", L"Pink" },
            { L"InkToolbarToolButtonSelectedStateName", L"selected" },
            { L"InkToolbarToolButtonSelectedNameFormat", L"%1!s!, %2!s!" },
            { L"InkToolbarPenConfigurationSizeSliderName", L"Pen Size" },
            { L"InkToolbarStrokeWidthSliderRangeFormat", L"Minimum %1!s!, maximum %2!s!" },
            { L"InkToolbarStrokeWidthSliderNameFormat", L"%1!s!, %2!s!" },
            { L"InkToolbarBallpointPenFlyoutName", L"Ballpoint pen flyout" },
            { L"InkToolbarPencilFlyoutName", L"Pencil flyout" },
            { L"InkToolbarHighlighterFlyoutName", L"Highlighter flyout" },
            { L"InkToolbarEraserFlyoutName", L"Eraser flyout" },
            { L"InkToolbarStencilFlyoutName", L"Stencil flyout" },
        };
        for (auto const& [name, value] : fallback)
            if (name == key) return hstring(value);
        return {};
    }

    void Log(HRESULT error, wchar_t const* area) noexcept
    {
        wchar_t message[256]{};
        swprintf_s(message, L"InkToolbar %s (0x%08X)\n", area, static_cast<unsigned>(error));
        OutputDebugStringW(message);
    }

    void NotifyExpansion(UIElement const& button, Automation::ExpandCollapseState before, Automation::ExpandCollapseState after)
    {
        if (auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(button))
            peer.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                box_value(before), box_value(after));
    }
}
