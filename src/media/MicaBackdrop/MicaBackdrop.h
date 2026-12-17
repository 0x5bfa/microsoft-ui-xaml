// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.MicaBackdrop.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct MicaBackdrop : generated::MicaBackdropT<MicaBackdrop>
    {
        static UI::Composition::SystemBackdrops::MicaKind DefaultKind();

        void replaced(Property const& property, Object const& oldValue, Object const& value) override;

    private:
        Controller create_controller() override;
    };
}
