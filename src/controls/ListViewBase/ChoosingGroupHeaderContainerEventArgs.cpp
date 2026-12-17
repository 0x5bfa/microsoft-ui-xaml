// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ChoosingGroupHeaderContainerEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    int32_t ChoosingGroupHeaderContainerEventArgs::GroupIndex() const { return index; }

    winrt::Windows::Foundation::IInspectable ChoosingGroupHeaderContainerEventArgs::Group() { return group.get(); }

    ChoosingGroupHeaderContainerEventArgs::Header ChoosingGroupHeaderContainerEventArgs::GroupHeaderContainer() { return container.get(); }

    void ChoosingGroupHeaderContainerEventArgs::GroupHeaderContainer(Header const& value) { container.set(value); }
}
