// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.UI.Composition.h>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using BackdropTarget = UI::Composition::ICompositionSupportsSystemBackdrop;
    using SystemBrush = winrt::Windows::UI::Composition::CompositionBrush;

    // Both projected interfaces call SystemBackdrop(). Let the return type
    // selected by the ABI producer distinguish the XAML object from its brush.
    struct BackdropValue
    {
        Media::SystemBackdrop value;
        UI::Content::ContentIsland island;
        operator Media::SystemBackdrop() const { return value; }
        operator SystemBrush() const { return island.SystemBackdrop(); }
    };

    // Hold both ends across overridable callbacks. A disconnect can close
    // the host or reenter a setter and install a different backdrop.
    template<class Store>
    void replace_backdrop(Media::SystemBackdrop previous, Media::SystemBackdrop next, BackdropTarget target,
        Xaml::XamlRoot root, uint64_t& generation, Store store)
    {
        // Only explicit setters reach this point with equal values. During
        // disconnection the stored value is already null. A reentrant clear
        // must still cancel the pending replacement without firing events.
        if (previous == next)
        {
            if (!next) ++generation;
            return;
        }
        auto revision = ++generation;
        store(nullptr);
        if (previous) previous.as<Media::ISystemBackdropOverrides>().OnTargetDisconnected(target);
        if (!next || generation != revision || !root.ContentIsland()) return;
        store(next);
        try { next.as<Media::ISystemBackdropOverrides>().OnTargetConnected(target, root); }
        catch (...)
        {
            if (generation == revision)
            {
                store(nullptr);
                // A custom implementation can fail after its base has attached.
                try { next.as<Media::ISystemBackdropOverrides>().OnTargetDisconnected(target); } catch (...) {}
            }
            throw;
        }
    }

    struct BackdropConnection
    {
        explicit BackdropConnection(mux::runtime::Lifetime& owner) : value(owner) {}

        void set(Media::SystemBackdrop next, BackdropTarget const& target, Xaml::XamlRoot root)
        {
            replace_backdrop(value.get(), next, target, root, generation,
                [this](Media::SystemBackdrop const& update) { value.set(update); });
        }

        mux::runtime::tracker_ref<Media::SystemBackdrop> value;
        uint64_t generation{};
    };
}
