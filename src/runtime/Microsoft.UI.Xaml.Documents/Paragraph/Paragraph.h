// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.Paragraph.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct Paragraph : generated::ParagraphT<Paragraph>
    {
        Documents::InlineCollection Inlines();
        mux::runtime::tracker_ref<Documents::InlineCollection> inlines{ tracking };
    };
}
