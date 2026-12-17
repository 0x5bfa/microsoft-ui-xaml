// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ChoosingItemContainerEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    int32_t ChoosingItemContainerEventArgs::ItemIndex() const { return index; }

    winrt::Windows::Foundation::IInspectable ChoosingItemContainerEventArgs::Item() { return item.get(); }

    ChoosingItemContainerEventArgs::Row ChoosingItemContainerEventArgs::ItemContainer() { return container.get(); }

    void ChoosingItemContainerEventArgs::ItemContainer(Row const& value) { container.set(value); }

    bool ChoosingItemContainerEventArgs::IsContainerPrepared() const { return prepared; }

    void ChoosingItemContainerEventArgs::IsContainerPrepared(bool value) { prepared = value; }
}
