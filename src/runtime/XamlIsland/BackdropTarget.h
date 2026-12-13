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

    struct BackdropConnection
    {
        explicit BackdropConnection(mux::runtime::Lifetime& owner) : value(owner) {}

        // OnTargetDisconnected may close the host or replace the backdrop.
        // Retain the root independently of the host member across the callback.
        void set(Media::SystemBackdrop next, BackdropTarget const& target, Xaml::XamlRoot root)
        {
            auto previous = value.get();
            if (previous == next) return;
            auto revision = ++generation;
            value.set(nullptr);
            if (previous) previous.as<Media::ISystemBackdropOverrides>().OnTargetDisconnected(target);
            if (!next || generation != revision || !root.ContentIsland()) return;
            value.set(next);
            try { next.as<Media::ISystemBackdropOverrides>().OnTargetConnected(target, root); }
            catch (...)
            {
                if (generation == revision) value.set(nullptr);
                throw;
            }
        }

        mux::runtime::tracker_ref<Media::SystemBackdrop> value;
        uint64_t generation{};
    };
}
