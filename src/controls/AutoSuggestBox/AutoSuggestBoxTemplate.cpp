// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "framework/ResourceLoader/strings/Strings.h"
#include "controls/AutoSuggestBox/AutoSuggestBox.h"
#include "controls/TextBox/TextEntry.h"
#include "controls/TextBox/TextBox.h"
#include "Controls.Primitives.AutoSuggestBoxHelper.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_AUTOSUGGESTBOXTEMPLATE
#include "controls/AutoSuggestBox/AutoSuggestBox.cpp"
#undef WINUI_XAML_FROM_AUTOSUGGESTBOXTEMPLATE
}
