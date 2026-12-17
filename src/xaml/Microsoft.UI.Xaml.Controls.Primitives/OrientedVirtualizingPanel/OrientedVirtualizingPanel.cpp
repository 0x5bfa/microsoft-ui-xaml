// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_VIRTUALIZINGPANEL)
    void OrientedVirtualizingPanel::GetInsertionIndexes(winrt::Windows::Foundation::Point const& position,
        int32_t& first, int32_t& second)
    {
        float along = layout.vertical ? position.Y : position.X;
        float across = layout.vertical ? position.X : position.Y;
        if (!layout.external)
        {
            along += layout.vertical ? layout.y : layout.x;
            across += layout.vertical ? layout.x : layout.y;
        }
        int32_t index{};
        for (auto const& slot : layout.slots)
        {
            if (slot.index < 0) continue;
            auto const& rect = slot.rect;
            index = slot.index;
            if (!layout.wrapping)
            {
                if (along <= rect.Y + rect.Height / 2) break;
            }
            else if (along < rect.Y || (along < rect.Y + rect.Height && across <= rect.X + rect.Width / 2)) break;
            ++index;
        }
        first = index - 1;
        second = index < layout.count ? index : -1;
    }
#else
#include "Controls.Primitives.OrientedVirtualizingPanel.factory.g.inl"
#endif
