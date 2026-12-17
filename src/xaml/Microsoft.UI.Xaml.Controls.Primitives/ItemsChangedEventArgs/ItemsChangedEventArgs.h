// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ItemsChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ItemsChangedEventArgs : ItemsChangedEventArgsT<ItemsChangedEventArgs>
    {
        using PositionType = Primitives::GeneratorPosition;
        ItemsChangedEventArgs(int32_t action, PositionType position, int32_t count, int32_t realized);
        int32_t Action();
        PositionType Position();
        PositionType OldPosition();
        int32_t ItemCount();
        int32_t ItemUICount();
    private:
        int32_t action;
        PositionType position;
        int32_t count, realized;
    };
}
