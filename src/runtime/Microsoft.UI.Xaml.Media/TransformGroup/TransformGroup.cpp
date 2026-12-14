// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Collections/GroupValidation.h"
#include "runtime/Microsoft.UI.Xaml.Media/TransformCollection/TransformCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/TransformGroup/TransformGroup.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    TransformCollection::TransformCollection()
    {
        validate = [this](auto const&, auto const& next)
        {
            mux::runtime::validate_group<Media::TransformGroup, Media::TransformCollection>(next, get_strong().as<Media::TransformCollection>(), nullptr);
        };
    }

    void TransformGroup::replacing(Property const& key, Object const& old, Object const& next)
    {
        Transform::replacing(key, old, next);
        if (&key == &ChildrenDescriptor && next)
        {
            auto values = next.as<Media::TransformCollection>();
            std::vector<Media::Transform> pending;
            for (auto const& child : values) pending.push_back(child);
            mux::runtime::validate_group<Media::TransformGroup, Media::TransformCollection>(std::move(pending), nullptr, get_strong().as<Media::TransformGroup>());
        }
    }

    TransformGroup::Affine TransformGroup::matrix()
    {
        auto result = Affine::Identity();
        if (auto values = Children())
            for (auto const& child : values) result = result * get_self<Transform>(child)->matrix();
        return result;
    }

    Media::Matrix TransformGroup::Value()
    {
        auto m = matrix();
        return { m._11, m._12, m._21, m._22, m._31, m._32 };
    }
}
