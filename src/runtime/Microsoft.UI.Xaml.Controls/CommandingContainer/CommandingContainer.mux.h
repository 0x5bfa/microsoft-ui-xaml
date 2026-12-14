// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CommandingContainer.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandContext.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CommandingContainer : generated::CommandingContainerT<CommandingContainer>
    {
        // The shipped activation factory also supports activation as a ContentPresenter.
        template<class Base> struct Factory : Base
        {
            Object ActivateInstance() const { return make<CommandingContainer>(); }
        };

        CommandingContainer();
        static void NotifyContextChanged(Xaml::DependencyObject const& target);
        static mux::runtime::CommandContext focused_context();
        void replaced(Property const&, Object const&, Object const&) override;
        void loaded(bool live, bool deferred) override;

    private:
        static Controls::CommandingContainer find_container(Xaml::DependencyObject, Controls::ItemsControl&);
        void watch_target();
        void got_focus(Xaml::RoutedEventArgs const&, bool external);

        Xaml::UIElement::GotFocus_revoker m_targetFocus;
        weak_ref<Xaml::DependencyObject> m_target;
        weak_ref<Controls::ItemsControl> m_list;
    };
}
