// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/RichEditBox/RichEditBox.h"
#include "controls/TextBox/TextBox.h"
#include "controls/TextBox/TextEntry.h"
#include "controls/TextBlock/TextBlock.h"
#include "controls/TextBox/ContextMenuEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        template<class Args>
        using RichHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Args>;
    }

#define WINUI_XAML_FROM_RICHEDITVIEW
#include "controls/RichEditBox/RichEditBox.cpp"
#undef WINUI_XAML_FROM_RICHEDITVIEW
}
