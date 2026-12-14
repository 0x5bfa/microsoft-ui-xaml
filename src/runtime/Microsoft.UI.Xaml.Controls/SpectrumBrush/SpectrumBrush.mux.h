// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.SpectrumBrush.mux.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct SpectrumBrush : generated::SpectrumBrushT<SpectrumBrush>
    {
        static double DefaultMaxSurfaceOpacity() { return 1.0; }
        void OnConnected();
        void OnDisconnected();
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        void update();
        bool connected{};
    };
}
