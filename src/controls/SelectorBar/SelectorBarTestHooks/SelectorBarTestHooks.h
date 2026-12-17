// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.SelectorBarTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct SelectorBarTestHooks : SelectorBarTestHooksT<SelectorBarTestHooks>
    {
        static Xaml::Controls::ItemsView GetItemsViewPart(Xaml::Controls::SelectorBar const&);
    };
}
