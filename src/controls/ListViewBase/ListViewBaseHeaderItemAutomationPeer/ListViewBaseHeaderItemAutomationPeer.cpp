// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LISTVIEWBASEHEADERITEM)
    AutomationPeer::Object ListViewBaseHeaderItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto header = Owner().try_as<Controls::ListViewBaseHeaderItem>();
        if (pattern == Pattern::Invoke && header && get_self<HeaderItem>(header)->can_invoke())
            return make<HeaderInvokeProvider>(header);
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    int32_t ListViewBaseHeaderItemAutomationPeer::GetPositionInSetCore()
    {
        auto header = Owner().try_as<Controls::ListViewBaseHeaderItem>();
        return header ? get_self<HeaderItem>(header)->groupIndex + 1 : 0;
    }

    int32_t ListViewBaseHeaderItemAutomationPeer::GetSizeOfSetCore()
    {
        auto list = Controls::ItemsControl::GetItemsOwner(Owner());
        auto view = list ? list.ItemsSource().try_as<Data::ICollectionView>() : nullptr;
        return view && view.CollectionGroups() ? int32_t(view.CollectionGroups().Size()) : 0;
    }

    collections::IVector<AutomationPeer::Peer> ListViewBaseHeaderItemAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        auto header = Owner();
        auto list = Controls::ItemsControl::GetItemsOwner(header);
        if (!list) return result;
        auto parent = CreatePeerForElement(list).try_as<Peers::ItemsControlAutomationPeer>();
        if (parent)
            for (int32_t i = 0; i < int32_t(list.Items().Size()); ++i)
            {
                auto row = list.ContainerFromIndex(i);
                if (row && list.GroupHeaderContainerFromItemContainer(row) == header)
                    if (auto peer = parent.CreateItemAutomationPeer(list.Items().GetAt(i))) result.Append(peer);
            }
        return result;
    }

    AutomationPeer::Rect ListViewBaseHeaderItemAutomationPeer::GetBoundingRectangleCore()
    {
        auto bounds = FrameworkElementAutomationPeer::GetBoundingRectangleCore();
        for (auto const& child : GetChildrenCore())
        {
            auto r = child.GetBoundingRectangle();
            if (!r.Width || !r.Height) continue;
            auto right = std::max(bounds.X + bounds.Width, r.X + r.Width);
            auto bottom = std::max(bounds.Y + bounds.Height, r.Y + r.Height);
            bounds.X = std::min(bounds.X, r.X);
            bounds.Y = std::min(bounds.Y, r.Y);
            bounds.Width = right - bounds.X;
            bounds.Height = bottom - bounds.Y;
        }
        return bounds;
    }
#else
#include "Automation.Peers.ListViewBaseHeaderItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListViewBaseHeaderItemAutomationPeer::ListViewBaseHeaderItemAutomationPeer(Controls::ListViewBaseHeaderItem const& value) { owner = value; }

    hstring ListViewBaseHeaderItemAutomationPeer::GetClassNameCore() { return L"ListViewBaseHeaderItem"; }

    ListViewBaseHeaderItemAutomationPeer::Type ListViewBaseHeaderItemAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }
}
#endif
