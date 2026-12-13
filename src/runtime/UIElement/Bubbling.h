// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    // Unlike the preview route, the bubble follows the parent *after* each
    // handler. Reparenting may revisit a node without forming a tree cycle.
    template<class Dispatch> void bubble(Visual item, Dispatch dispatch)
    {
        using Node = xaml::implementation::UIElement;
        auto root = item.XamlRoot();
        Visuals seen;
        while (item && item.XamlRoot() == root)
        {
            if (std::find(seen.begin(), seen.end(), item) != seen.end()) break;
            seen.push_back(item);
            auto& node = Node::node(item);
            dispatch(node);
            item = node.visual_parent();
        }
    }
}
