// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.IconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct IconSource : generated::IconSourceT<IconSource>
    {
        Controls::IconElement CreateIconElement();
        virtual Controls::IconElement CreateIconElementCore() { return nullptr; }
        virtual Identifier GetIconElementPropertyCore(Identifier const& key);
        void replaced(Property const&, Object const&, Object const&) override;
        std::vector<weak_ref<Controls::IconElement>> icons;
    };
}
