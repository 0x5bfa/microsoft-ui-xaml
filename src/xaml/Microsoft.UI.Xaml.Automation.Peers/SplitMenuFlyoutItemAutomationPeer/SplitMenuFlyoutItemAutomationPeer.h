// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SplitMenuFlyoutItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SplitMenuFlyoutItemAutomationPeer : generated::SplitMenuFlyoutItemAutomationPeerT<SplitMenuFlyoutItemAutomationPeer>
    {
        explicit SplitMenuFlyoutItemAutomationPeer(Controls::SplitMenuFlyoutItem const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Type GetAutomationControlTypeCore() override { return Type::MenuItem; }
        hstring GetClassNameCore() override { return L"SplitMenuFlyoutItem"; }
        hstring GetNameCore() override;
        hstring GetAcceleratorKeyCore() override;
        int32_t GetPositionInSetCore() override;
        int32_t GetSizeOfSetCore() override;
        bool HasKeyboardFocusCore() override;
        bool IsKeyboardFocusableCore() override;
        Peer GetPeerFromPointCore(Point const&) override;
        Rect GetBoundingRectangleCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::Invoke || pattern == Pattern::ExpandCollapse ?
                get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

        void Invoke();
        void Expand();
        void Collapse();
        Automation::ExpandCollapseState ExpandCollapseState();

    private:
        Peer primary_peer();
    };
}
