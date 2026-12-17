// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Markup.XamlReader.g.h"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    struct XamlReader : XamlReaderT<XamlReader>
    {
        static mux::runtime::Object Load(hstring const& xaml);
        static mux::runtime::Object LoadWithInitialTemplateValidation(hstring const& xaml);
    };
}
