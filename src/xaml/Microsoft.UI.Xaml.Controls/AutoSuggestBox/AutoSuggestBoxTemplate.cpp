// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
#include "Controls.Primitives.AutoSuggestBoxHelper.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_AUTOSUGGESTBOXTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBox.cpp"
#undef WINUI_XAML_FROM_AUTOSUGGESTBOXTEMPLATE
}
