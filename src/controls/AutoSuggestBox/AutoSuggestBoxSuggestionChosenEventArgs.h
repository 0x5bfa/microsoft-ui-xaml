// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "framework/DependencyObject/DependencyObject.h"
#include "Controls.AutoSuggestBoxSuggestionChosenEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AutoSuggestBoxSuggestionChosenEventArgs : AutoSuggestBoxSuggestionChosenEventArgsT<AutoSuggestBoxSuggestionChosenEventArgs, Xaml::implementation::DependencyObject>
    {
        AutoSuggestBoxSuggestionChosenEventArgs() = default;
        explicit AutoSuggestBoxSuggestionChosenEventArgs(Object const& item);
        Object SelectedItem();
    private:
        mux::runtime::tracker_ref<Object> selected{ tracking };
    };
}
