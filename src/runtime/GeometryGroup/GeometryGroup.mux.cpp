// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/GeometryCollection/GeometryCollection.mux.h"
#include "runtime/GeometryGroup/GeometryGroup.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    // A cycle can be introduced either by inserting a group into a list
    // or by replacing Children with a list that already reaches the group.
    static void validate_tree(std::vector<Media::Geometry> pending,
        Media::GeometryCollection const& list, Media::GeometryGroup const& owner)
    {
        std::set<void*> visited;
        while (!pending.empty())
        {
            auto item = pending.back();
            pending.pop_back();
            if (!item || !visited.insert(get_abi(item)).second) continue;
            if (auto group = item.try_as<Media::GeometryGroup>())
            {
                if (group == owner) throw hresult_invalid_argument();
                if (auto children = group.Children())
                {
                    if (children == list) throw hresult_invalid_argument();
                    for (auto const& child : children) pending.push_back(child);
                }
            }
        }
    }

    GeometryCollection::GeometryCollection()
    {
        validate = [this](auto const&, auto const& next)
        {
            validate_tree(next, get_strong().as<Media::GeometryCollection>(), nullptr);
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
            validate_tree(std::move(pending), nullptr, get_strong().as<Media::GeometryGroup>());
        }
    }
}
