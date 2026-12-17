// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooksInteractionSourcesChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ScrollPresenterTestHooksInteractionSourcesChangedEventArgs::ScrollPresenterTestHooksInteractionSourcesChangedEventArgs(Sources const& value) : sources(value) {}

    ScrollPresenterTestHooksInteractionSourcesChangedEventArgs::Sources ScrollPresenterTestHooksInteractionSourcesChangedEventArgs::InteractionSources() { return sources; }
}
