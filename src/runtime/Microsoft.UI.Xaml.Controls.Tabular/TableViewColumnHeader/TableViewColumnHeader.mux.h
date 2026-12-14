// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewColumnHeader.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewColumnHeader : generated::TableViewColumnHeaderT<TableViewColumnHeader>
    {
        Peer OnCreateAutomationPeer() override;
        using PointerArgs = Xaml::Input::PointerRoutedEventArgs;
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerMoved(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const& args) override { finish(args, true); }
        void OnPointerCanceled(PointerArgs const& args) override { finish(args, false); }
        void OnPointerCaptureLost(PointerArgs const& args) override { finish(args, false); }
        void finish(PointerArgs const&, bool commit);
        uint32_t pointer{};
        double origin{};
        bool suppressTap{};
        Tabular::TableViewColumn Column() { return column.get(); }
        mux::runtime::tracker_ref<Tabular::TableViewColumn> column{ tracking };
    };
}
