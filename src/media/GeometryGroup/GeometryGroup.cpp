// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "framework/Collections/GroupValidation.h"
#include "media/GeometryCollection/GeometryCollection.h"
#include "media/GeometryGroup/GeometryGroup.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
#define WINUI_XAML_GEOMETRYGROUP
#include "media/GeometryCollection/GeometryCollection.cpp"
#undef WINUI_XAML_GEOMETRYGROUP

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

    GeometryGroup::Object GeometryGroup::initial(Property const& key)
    {
        if (&key != &ChildrenDescriptor) return Geometry::initial(key);
        if (!list.get()) list.set(Media::GeometryCollection());
        return list.get();
    }
}
