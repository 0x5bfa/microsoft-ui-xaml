// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Collections/GroupValidation.h"
#include "runtime/Microsoft.UI.Xaml.Media/GeometryCollection/GeometryCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/GeometryGroup/GeometryGroup.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    GeometryCollection::GeometryCollection()
    {
        validate = [this](auto const&, auto const& next)
        {
            mux::runtime::validate_group<Media::GeometryGroup, Media::GeometryCollection>(next, get_strong().as<Media::GeometryCollection>(), nullptr);
        };
    }

    void GeometryGroup::replacing(Property const& key, Object const& old, Object const& next)
    {
        Geometry::replacing(key, old, next);
        if (&key == &ChildrenDescriptor && next)
        {
            auto values = next.as<Media::GeometryCollection>();
            std::vector<Media::Geometry> pending;
            for (auto const& child : values) pending.push_back(child);
            mux::runtime::validate_group<Media::GeometryGroup, Media::GeometryCollection>(std::move(pending), nullptr, get_strong().as<Media::GeometryGroup>());
        }
    }
}
