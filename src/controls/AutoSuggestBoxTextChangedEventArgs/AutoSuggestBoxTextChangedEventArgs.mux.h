// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AutoSuggestBoxTextChangedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AutoSuggestBoxTextChangedEventArgs : generated::AutoSuggestBoxTextChangedEventArgsT<AutoSuggestBoxTextChangedEventArgs, Xaml::implementation::DependencyObject>
    {
        using Change = Controls::AutoSuggestionBoxTextChangeReason;
        static Change DefaultReason() { return Change::ProgrammaticChange; }
        bool CheckCurrent() { return !generation.expired(); }
        // A new text change replaces the owner's token, invalidating outstanding arguments.
        std::weak_ptr<void> generation;
    };
}
