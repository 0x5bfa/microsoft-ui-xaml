// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.AutoSuggestBoxTextChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AutoSuggestBoxTextChangedEventArgs::Change AutoSuggestBoxTextChangedEventArgs::DefaultReason() { return Change::ProgrammaticChange; }

    bool AutoSuggestBoxTextChangedEventArgs::CheckCurrent() { return !generation.expired(); }
}
