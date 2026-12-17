// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using Hooks = UI::Private::Controls::implementation::ScrollPresenterTestHooks;
#define WINUI_XAML_FROM_SCROLLCONTROLLERS
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.cpp"
#undef WINUI_XAML_FROM_SCROLLCONTROLLERS
}
