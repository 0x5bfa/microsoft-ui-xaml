// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Composition.Interactions.h>
#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooksInteractionSourcesChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ScrollPresenterTestHooksInteractionSourcesChangedEventArgs : ScrollPresenterTestHooksInteractionSourcesChangedEventArgsT<ScrollPresenterTestHooksInteractionSourcesChangedEventArgs>
    {
        using Sources = UI::Composition::Interactions::CompositionInteractionSourceCollection;
        explicit ScrollPresenterTestHooksInteractionSourcesChangedEventArgs(Sources const& value) : sources(value) {}
        Sources InteractionSources() { return sources; }

    private:
        Sources sources;
    };
}
