// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SELECTORBAR)
    Xaml::Controls::ItemsView SelectorBarTestHooks::GetItemsViewPart(Xaml::Controls::SelectorBar const& bar)
    {
        return bar ? get_self<Xaml::Controls::implementation::SelectorBar>(bar)->items_view() : nullptr;
    }
#else
#include "Microsoft.UI.Private.Controls.SelectorBarTestHooks.factory.g.inl"
#endif
