// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.AutoSuggestBoxQuerySubmittedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AutoSuggestBoxQuerySubmittedEventArgs::AutoSuggestBoxQuerySubmittedEventArgs(hstring const& value, Object const& item) : query(value) { chosen.set(item); }

    hstring AutoSuggestBoxQuerySubmittedEventArgs::QueryText() const { return query; }

    AutoSuggestBoxQuerySubmittedEventArgs::Object AutoSuggestBoxQuerySubmittedEventArgs::ChosenSuggestion() { return chosen.get(); }
}
