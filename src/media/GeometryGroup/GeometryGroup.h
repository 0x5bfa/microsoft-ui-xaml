// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.GeometryGroup.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct GeometryGroup : generated::GeometryGroupT<GeometryGroup>
    {
        void replacing(Property const&, Object const&, Object const&) override;
        Object initial(Property const& key) override;

        mux::runtime::tracker_ref<Media::GeometryCollection> list{ tracking };
    };
}
