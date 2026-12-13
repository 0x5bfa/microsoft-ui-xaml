// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs : ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgsT<ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs>
    {
        ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs(bool running, hstring const& property) :
            started(running), name(property) {}
        bool IsExpressionAnimationStarted() { return started; }
        hstring PropertyName() { return name; }

    private:
        bool started;
        hstring name;
    };
}
