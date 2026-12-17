// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/FocusEngagedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/FocusDisengagedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Input/FocusManager/FocusNavigation.h"

namespace mux::runtime
{
    xaml::Controls::Control engaged_control(Visual current)
    {
        while (current)
        {
            if (auto item = current.try_as<xaml::Controls::Control>(); item && item.IsFocusEngaged()) return item;
            current = xaml::implementation::UIElement::node(current).visual_parent();
        }
        return nullptr;
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FOCUSENGAGEMENT
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.cpp"
#undef WINUI_XAML_FOCUSENGAGEMENT
}
