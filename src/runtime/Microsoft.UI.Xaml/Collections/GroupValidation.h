// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    // A cycle can be introduced either by inserting a group into a list
    // or by replacing Children with a list that already reaches the group.
    template<class Group, class Collection, class Item>
    void validate_group(std::vector<Item> pending, Collection const& list, Group const& owner)
    {
        std::set<void*> visited;
        while (!pending.empty())
        {
            auto item = pending.back();
            pending.pop_back();
            if (!item || !visited.insert(winrt::get_abi(item)).second) continue;
            if (auto group = item.template try_as<Group>())
            {
                if (group == owner) throw winrt::hresult_invalid_argument();
                if (auto children = group.Children())
                {
                    if (children == list) throw winrt::hresult_invalid_argument();
                    for (auto const& child : children) pending.push_back(child);
                }
            }
        }
    }
}
