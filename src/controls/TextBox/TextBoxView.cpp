// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/TextBox/TextBox.h"
#include "controls/TextBox/TextEntry.h"
#include "controls/TextBlock/TextBlock.h"
#include "core/hosting/Host.h"
#include <d2d1_1.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using VisibilityState = Xaml::Visibility;

#define WINUI_XAML_FROM_TEXTBOXVIEW_1
#include "controls/TextBox/TextBox.cpp"
#undef WINUI_XAML_FROM_TEXTBOXVIEW_1

    // Borrow the masked presenter's text format. Only DirectWrite sees the revealed characters.
    // Neither the TextBlock nor its automation peer ever receives a plaintext Text property.
#define WINUI_XAML_FROM_TEXTBOXVIEW_2
#include "controls/TextBox/TextBox.cpp"
#undef WINUI_XAML_FROM_TEXTBOXVIEW_2
}
