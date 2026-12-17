// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsView/ItemsView.h"
#include "xaml/Microsoft.UI.Private.Controls/ItemsViewTestHooks/ItemsViewTestHooks.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Hooks = UI::Private::Controls::implementation::ItemsViewTestHooks;
        using Order = Controls::IndexBasedLayoutOrientation;

        bool focusable_item(Xaml::UIElement const& element)
        {
            auto control = element.try_as<Controls::Control>();
            return control && (control.IsEnabled() || control.AllowFocusWhenDisabled()) &&
                control.IsTabStop() && control.Visibility() == Xaml::Visibility::Visible;
        }
    }

#define WINUI_XAML_FROM_ITEMSVIEWNAVIGATION
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsView/ItemsView.cpp"
#undef WINUI_XAML_FROM_ITEMSVIEWNAVIGATION
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
#define WINUI_XAML_ITEMSVIEWNAVIGATION
#include "xaml/Microsoft.UI.Private.Controls/ItemsViewTestHooks/ItemsViewTestHooks.cpp"
#undef WINUI_XAML_ITEMSVIEWNAVIGATION
}
