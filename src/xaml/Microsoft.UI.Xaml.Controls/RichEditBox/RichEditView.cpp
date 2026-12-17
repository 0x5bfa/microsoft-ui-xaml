// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/ContextMenuEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        template<class Args>
        using RichHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Args>;
    }

#define WINUI_XAML_FROM_RICHEDITVIEW
#include "xaml/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.cpp"
#undef WINUI_XAML_FROM_RICHEDITVIEW
}
