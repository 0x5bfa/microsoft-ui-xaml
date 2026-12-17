// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.FilterEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    FilterEventArgs::FilterEventArgs(mux::runtime::Object const& value) { item.set(value); }

    mux::runtime::Object FilterEventArgs::Item() const { return item.get(); }

    bool FilterEventArgs::Accepted() const { return accepted; }

    void FilterEventArgs::Accepted(bool value) { accepted = value; }
}
