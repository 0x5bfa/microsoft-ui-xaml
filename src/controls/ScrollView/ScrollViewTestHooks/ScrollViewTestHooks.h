// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/ScrollView/ScrollView.h"
#include "Microsoft.UI.Private.Controls.ScrollViewTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ScrollViewTestHooks : ScrollViewTestHooksT<ScrollViewTestHooks>
    {
        using Flag = winrt::Windows::Foundation::IReference<bool>;
        static Flag GetAutoHideScrollControllers(Xaml::Controls::ScrollView const& view);
        static void SetAutoHideScrollControllers(Xaml::Controls::ScrollView const& view, Flag const& value);
    };
}
