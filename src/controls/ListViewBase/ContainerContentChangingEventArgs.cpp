// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ContainerContentChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Primitives::SelectorItem ContainerContentChangingEventArgs::ItemContainer() { return container.get(); }

    bool ContainerContentChangingEventArgs::InRecycleQueue() const { return recycling; }

    int32_t ContainerContentChangingEventArgs::ItemIndex() const { return index; }

    winrt::Windows::Foundation::IInspectable ContainerContentChangingEventArgs::Item() { return item.get(); }

    uint32_t ContainerContentChangingEventArgs::Phase() const { return phase; }

    bool ContainerContentChangingEventArgs::Handled() const { return handled; }

    void ContainerContentChangingEventArgs::Handled(bool value) { handled = value; }

    void ContainerContentChangingEventArgs::RegisterUpdateCallback(Callback const& value) { RegisterUpdateCallback(phase + 1, value); }

    void ContainerContentChangingEventArgs::RegisterUpdateCallback(uint32_t next, Callback const& value)
    {
            phase = next;
            callback.set(value);
        }
}
