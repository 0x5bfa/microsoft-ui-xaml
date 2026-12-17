// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs::ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs(bool running, hstring const& property) :
            started(running), name(property) {}

    bool ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs::IsExpressionAnimationStarted() { return started; }

    hstring ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs::PropertyName() { return name; }
}
