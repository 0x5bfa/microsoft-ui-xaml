// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.Hyperlink.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct Hyperlink : generated::HyperlinkT<Hyperlink>
    {
        static Documents::UnderlineStyle DefaultUnderlineStyle();
        static bool DefaultIsTabStop();
        static Media::Brush DefaultForeground();
        bool Focus(Xaml::FocusState);
        void set_focus(Xaml::FocusState);
        void invoke();
    };
}
