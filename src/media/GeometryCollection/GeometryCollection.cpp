// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_GEOMETRYGROUP)
    GeometryCollection::GeometryCollection()
    {
        validate = [this](auto const&, auto const& next)
        {
            mux::runtime::validate_group<Media::GeometryGroup, Media::GeometryCollection>(next, get_strong().as<Media::GeometryCollection>(), nullptr);
        };
    }
#else
#include "Media.GeometryCollection.factory.g.inl"
#endif
