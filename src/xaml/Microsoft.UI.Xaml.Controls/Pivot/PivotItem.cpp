// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PRESENTERPEERS)
    PivotItem::Peer PivotItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::PivotItemAutomationPeer>(self().as<Controls::PivotItem>()).as<Peer>();
    }
#elif defined(WINUI_XAML_PIVOT)
    void PivotItem::replaced(Property const& key, Object const& old, Object const& value)
    {
        ContentControl::replaced(key, old, value);
        if (&key == &HeaderDescriptor)
            if (auto owner = ItemsControl::GetItemsOwner(self()).try_as<Controls::Pivot>())
                get_self<Pivot>(owner)->update_headers();
    }
#else
#include "Controls.PivotItem.factory.g.inl"
#endif
