// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooksAnchorEvaluatedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ScrollPresenterTestHooksAnchorEvaluatedEventArgs::ScrollPresenterTestHooksAnchorEvaluatedEventArgs(Xaml::UIElement const& value, double left, double top) :
            anchor(value), x(left), y(top) {}

    Xaml::UIElement ScrollPresenterTestHooksAnchorEvaluatedEventArgs::AnchorElement() { return anchor.get(); }

    double ScrollPresenterTestHooksAnchorEvaluatedEventArgs::ViewportAnchorPointHorizontalOffset() { return x; }

    double ScrollPresenterTestHooksAnchorEvaluatedEventArgs::ViewportAnchorPointVerticalOffset() { return y; }
}
