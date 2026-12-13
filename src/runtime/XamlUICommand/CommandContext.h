// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    struct CommandContext
    {
        xaml::DependencyObject target{ nullptr };
        xaml::Controls::ItemsControl list{ nullptr };
    };

    CommandContext focused_command_context();

    // A container remembers its targets weakly. Each event owns a snapshot
    // so focus changes during a callback cannot alter the remaining handlers.
    template<class D, class Base>
    struct CommandEventArgs : Tracked<D, Base>
    {
        explicit CommandEventArgs(CommandContext const& context)
        {
            m_target.set(context.target);
            m_list.set(context.list);
        }

        xaml::DependencyObject CommandTarget() { return m_target.get(); }
        xaml::Controls::ItemsControl ListCommandTarget() { return m_list.get(); }

    private:
        tracker_ref<xaml::DependencyObject> m_target{ this->tracking };
        tracker_ref<xaml::Controls::ItemsControl> m_list{ this->tracking };
    };
}
