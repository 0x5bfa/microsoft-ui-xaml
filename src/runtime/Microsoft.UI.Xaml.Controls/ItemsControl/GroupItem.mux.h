// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GroupItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GroupItem : generated::GroupItemT<GroupItem>
    {
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::GroupItemAutomationPeer(self().as<Controls::GroupItem>());
        }
        void OnGotFocus(Xaml::RoutedEventArgs const& args) override
        {
            ContentControl::OnGotFocus(args);
            if (args.OriginalSource() == self())
                if (auto header = GetTemplateChild(L"HeaderContent").try_as<Visual>()) header.Focus(FocusState());
        }
        void OnKeyDown(Input::KeyRoutedEventArgs const& args) override
        {
            if (args.Handled() || !IsEnabled()) return;
            auto key = args.Key();
            if (key != mux::runtime::Key::Down && key != mux::runtime::Key::Up) return;
            auto view = Controls::ItemsControl::GetItemsOwner(self());
            if (!view) return;
            for (int32_t i = 0; i < int32_t(view.Items().Size()); ++i)
            {
                auto row = view.ContainerFromIndex(i);
                if (!row || view.GroupHeaderContainerFromItemContainer(row) != self()) continue;
                if (key == mux::runtime::Key::Up) row = view.ContainerFromIndex(i - 1);
                if (auto target = row.try_as<Visual>()) args.Handled(target.Focus(Xaml::FocusState::Keyboard));
                break;
            }
        }
    };
}
