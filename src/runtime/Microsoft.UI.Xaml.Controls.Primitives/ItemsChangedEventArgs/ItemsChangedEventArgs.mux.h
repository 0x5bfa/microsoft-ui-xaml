// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ItemsChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ItemsChangedEventArgs : ItemsChangedEventArgsT<ItemsChangedEventArgs>
    {
        using PositionType = Primitives::GeneratorPosition;
        ItemsChangedEventArgs(int32_t action, PositionType position, int32_t count, int32_t realized)
            : action(action), position(position), count(count), realized(realized) {}
        int32_t Action() { return action; }
        PositionType Position() { return position; }
        PositionType OldPosition() { return { -1, 0 }; }
        int32_t ItemCount() { return count; }
        int32_t ItemUICount() { return realized; }
    private:
        int32_t action;
        PositionType position;
        int32_t count, realized;
    };
}
