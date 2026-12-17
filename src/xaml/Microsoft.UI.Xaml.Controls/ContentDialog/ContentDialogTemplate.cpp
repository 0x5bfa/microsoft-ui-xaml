// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.h"
#include "xaml/Microsoft.UI.Xaml.Input/XamlUICommand/CommandBindings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Kind = ContentDialogButton;
        constexpr Kind kinds[]{ Kind::Primary, Kind::Secondary, Kind::Close };
        constexpr wchar_t const* names[]{ L"PrimaryButton", L"SecondaryButton", L"CloseButton" };
        constexpr wchar_t const* visibilityStates[]{
            L"NoneVisible", L"PrimaryVisible", L"SecondaryVisible", L"PrimaryAndSecondaryVisible",
            L"CloseVisible", L"PrimaryAndCloseVisible", L"SecondaryAndCloseVisible", L"AllVisible"
        };
        constexpr wchar_t const* defaultStates[]{
            L"NoDefaultButton", L"PrimaryAsDefaultButton", L"SecondaryAsDefaultButton", L"CloseAsDefaultButton"
        };
        using AP = Automation::AutomationProperties;
    }

#define WINUI_XAML_FROM_CONTENTDIALOGTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.cpp"
#undef WINUI_XAML_FROM_CONTENTDIALOGTEMPLATE
}
