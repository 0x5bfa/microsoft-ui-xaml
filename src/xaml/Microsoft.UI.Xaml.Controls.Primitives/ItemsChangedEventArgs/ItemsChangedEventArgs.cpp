// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ItemsChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ItemsChangedEventArgs::ItemsChangedEventArgs(int32_t action, PositionType position, int32_t count, int32_t realized) : action(action), position(position), count(count), realized(realized) {}

    int32_t ItemsChangedEventArgs::Action() { return action; }

    ItemsChangedEventArgs::PositionType ItemsChangedEventArgs::Position() { return position; }

    ItemsChangedEventArgs::PositionType ItemsChangedEventArgs::OldPosition() { return { -1, 0 }; }

    int32_t ItemsChangedEventArgs::ItemCount() { return count; }

    int32_t ItemsChangedEventArgs::ItemUICount() { return realized; }
}
