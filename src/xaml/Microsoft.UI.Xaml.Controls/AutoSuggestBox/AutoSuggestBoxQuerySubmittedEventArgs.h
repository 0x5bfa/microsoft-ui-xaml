// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "Controls.AutoSuggestBoxQuerySubmittedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AutoSuggestBoxQuerySubmittedEventArgs : AutoSuggestBoxQuerySubmittedEventArgsT<AutoSuggestBoxQuerySubmittedEventArgs, Xaml::implementation::DependencyObject>
    {
        AutoSuggestBoxQuerySubmittedEventArgs() = default;
        AutoSuggestBoxQuerySubmittedEventArgs(hstring const& value, Object const& item);
        hstring QueryText() const;
        Object ChosenSuggestion();
    private:
        hstring query;
        mux::runtime::tracker_ref<Object> chosen{ tracking };
    };
}
