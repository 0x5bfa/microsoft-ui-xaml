// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.Span.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct Span : generated::SpanT<Span>
    {
        Documents::InlineCollection Inlines();
        void Inlines(Documents::InlineCollection const&);
        mux::runtime::tracker_ref<Documents::InlineCollection> inlines{ tracking };
    };
}
