// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.XamlAmbientLight.mux.g.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct XamlAmbientLight : generated::XamlAmbientLightT<XamlAmbientLight>
    {
        hstring GetId() override;
        void OnConnected(Element const& element) override;
        void OnDisconnected(Element const&) override;
        void changed(Property const& key) override;
    };
}
