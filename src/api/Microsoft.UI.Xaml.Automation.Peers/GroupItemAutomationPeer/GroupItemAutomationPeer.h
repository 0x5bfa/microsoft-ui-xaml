// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.GroupItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct GroupItemAutomationPeer : generated::GroupItemAutomationPeerT<GroupItemAutomationPeer>
    {
        explicit GroupItemAutomationPeer(Controls::GroupItem const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"GroupItem"; }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        collections::IVector<Peer> GetChildrenCore() override
        {
            auto result = FrameworkElementAutomationPeer::GetChildrenCore();
            if (!result) result = single_threaded_vector<Peer>();
            auto group = Owner();
            auto view = group ? Controls::ItemsControl::GetItemsOwner(group) : nullptr;
            if (view)
                if (auto peer = CreatePeerForElement(view).try_as<Peers::ItemsControlAutomationPeer>())
                    for (int32_t i = 0; i < int32_t(view.Items().Size()); ++i)
                    {
                        auto row = view.ContainerFromIndex(i);
                        if (row && view.GroupHeaderContainerFromItemContainer(row) == group)
                            if (auto item = peer.CreateItemAutomationPeer(view.Items().GetAt(i))) result.Append(item);
                    }
            return result;
        }
    };
}
