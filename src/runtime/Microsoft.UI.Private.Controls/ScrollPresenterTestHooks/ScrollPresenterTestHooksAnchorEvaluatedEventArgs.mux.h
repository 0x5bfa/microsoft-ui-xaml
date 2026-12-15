// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooksAnchorEvaluatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ScrollPresenterTestHooksAnchorEvaluatedEventArgs : ScrollPresenterTestHooksAnchorEvaluatedEventArgsT<ScrollPresenterTestHooksAnchorEvaluatedEventArgs>
    {
        ScrollPresenterTestHooksAnchorEvaluatedEventArgs(Xaml::UIElement const& value, double left, double top) :
            anchor(value), x(left), y(top) {}
        Xaml::UIElement AnchorElement() { return anchor.get(); }
        double ViewportAnchorPointHorizontalOffset() { return x; }
        double ViewportAnchorPointVerticalOffset() { return y; }

    private:
        weak_ref<Xaml::UIElement> anchor;
        double x, y;
    };
}
