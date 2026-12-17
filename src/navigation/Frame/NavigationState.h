// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Xaml.Navigation.h>

namespace mux::runtime::navigation
{
    using Entry = xaml::Navigation::PageStackEntry;

    // Only used while saving, restoring or changing history. The live stacks
    // and current entry belong to the frame's reference-tracked object graph.
    struct History
    {
        std::vector<Entry> back;
        Entry current{ nullptr };
        std::vector<Entry> forward;

        winrt::hstring serialize() const;
        static History deserialize(winrt::hstring const& state, bool suppressNavigate);
    };

    TypeName page_type(TypeName const&);
    Object activate(TypeName const&);
}
