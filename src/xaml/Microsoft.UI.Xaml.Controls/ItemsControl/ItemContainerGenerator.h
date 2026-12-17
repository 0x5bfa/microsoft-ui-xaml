// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemContainerGenerator.g.h"
#include "xaml/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemContainerGenerator : mux::runtime::Tracked<ItemContainerGenerator, ItemContainerGeneratorT<ItemContainerGenerator, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Container = Xaml::DependencyObject;
        using Position = Primitives::GeneratorPosition;
        using Direction = Primitives::GeneratorDirection;
        using Handler = Primitives::ItemsChangedEventHandler;
        explicit ItemContainerGenerator(Controls::ItemsControl const& value);
        event_token ItemsChanged(Handler const& value);
        void ItemsChanged(event_token const& token) noexcept;
        IInspectable ItemFromContainer(Container const& value);
        Container ContainerFromItem(IInspectable const& value);
        int32_t IndexFromContainer(Container const& value);
        Container ContainerFromIndex(int32_t index);
        Controls::ItemContainerGenerator GetItemContainerGeneratorForPanel(Controls::Panel const& panel);
        void StartAt(Position const& position, Direction direction, bool allowRealized);
        void Stop();
        Container GenerateNext(bool& isNewlyRealized);
        void PrepareItemContainer(Container const&);
        void RemoveAll();
        void Remove(Position const&, int32_t);
        void Recycle(Position const&, int32_t);
        Position GeneratorPositionFromIndex(int32_t);
        int32_t IndexFromGeneratorPosition(Position const&);
        void notify(winrt::Windows::Foundation::Collections::IVectorChangedEventArgs const&);
    private:
        Controls::ItemsControl source();
        void release(Position const&, int32_t, bool);
        weak_ref<Controls::ItemsControl> owner;
        mux::runtime::CollectionEvent<Handler> changed{ tracking };
        int32_t cursor{}, step{};
    };
}
