// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooksAnchorEvaluatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ScrollPresenterTestHooksAnchorEvaluatedEventArgs : ScrollPresenterTestHooksAnchorEvaluatedEventArgsT<ScrollPresenterTestHooksAnchorEvaluatedEventArgs>
    {
        ScrollPresenterTestHooksAnchorEvaluatedEventArgs(Xaml::UIElement const& value, double left, double top);
        Xaml::UIElement AnchorElement();
        double ViewportAnchorPointHorizontalOffset();
        double ViewportAnchorPointVerticalOffset();

    private:
        weak_ref<Xaml::UIElement> anchor;
        double x, y;
    };
}
