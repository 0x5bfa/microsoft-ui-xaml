// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"
#include "Controls.AutoSuggestBoxQuerySubmittedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AutoSuggestBoxQuerySubmittedEventArgs : AutoSuggestBoxQuerySubmittedEventArgsT<AutoSuggestBoxQuerySubmittedEventArgs, Xaml::implementation::DependencyObject>
    {
        AutoSuggestBoxQuerySubmittedEventArgs() = default;
        AutoSuggestBoxQuerySubmittedEventArgs(hstring const& value, Object const& item) : query(value) { chosen.set(item); }
        hstring QueryText() const { return query; }
        Object ChosenSuggestion() { return chosen.get(); }
    private:
        hstring query;
        mux::runtime::tracker_ref<Object> chosen{ tracking };
    };
}
