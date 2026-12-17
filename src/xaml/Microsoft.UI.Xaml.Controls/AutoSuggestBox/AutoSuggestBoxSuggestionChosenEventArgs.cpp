// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.AutoSuggestBoxSuggestionChosenEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AutoSuggestBoxSuggestionChosenEventArgs::AutoSuggestBoxSuggestionChosenEventArgs(Object const& item) { selected.set(item); }

    AutoSuggestBoxSuggestionChosenEventArgs::Object AutoSuggestBoxSuggestionChosenEventArgs::SelectedItem() { return selected.get(); }
}
