// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CommandingContainer/CommandingContainer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CommandingContextChangedEventArgs/CommandingContextChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"
#include "projection/idl/FeatureFlags.h"


namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        thread_local weak_ref<Xaml::XamlRoot> focusRoot;
    }

    CommandingContainer::CommandingContainer()
    {
        // Register for deferred loading as well as synchronous tree changes.
        Loaded([](Object const& sender, Xaml::RoutedEventArgs const&)
        {
            get_self<CommandingContainer>(sender.as<Controls::CommandingContainer>())->watch_target();
        });
        GotFocus([](Object const& sender, Xaml::RoutedEventArgs const& args)
        {
            get_self<CommandingContainer>(sender.as<Controls::CommandingContainer>())->got_focus(args, false);
        });
    }

    void CommandingContainer::loaded(bool live, bool deferred)
    {
        if (!live) m_targetFocus.revoke();
        ContentPresenter::loaded(live, deferred);
    }

    void CommandingContainer::watch_target()
    {
        if (m_targetFocus) return;
        if (auto target = CommandingTarget().try_as<Visual>())
        {
            m_targetFocus = target.GotFocus(auto_revoke, [weak = get_weak()](Object const&, Xaml::RoutedEventArgs const& args)
            {
                if (auto self = weak.get()) self->got_focus(args, true);
            });
        }
    }

    void CommandingContainer::replaced(Property const& key, Object const& old, Object const& next)
    {
        ContentPresenter::replaced(key, old, next);
        if (&key != &CommandingTargetDescriptor) return;

        m_targetFocus.revoke();
        m_target = {};
        m_list = {};
        // A null local value on the previous target is observable even
        // when the private commanding extensions are disabled.
        if (old) SetCommandingContainer(old.as<Xaml::DependencyObject>(), nullptr);
        if (!next || CommandingTarget() != next) return;
        if (Feature_CommandingImprovements::IsEnabled())
            SetCommandingContainer(next.as<Xaml::DependencyObject>(), self().as<Controls::CommandingContainer>());
        watch_target();
    }

    void CommandingContainer::got_focus(Xaml::RoutedEventArgs const& args, bool external)
    {
        auto source = args.OriginalSource().try_as<Visual>();
        if (!source) return;
        auto owner = node(source).host();
        // A deferred GotFocus may already have been superseded.
        if (!owner || owner->focused.get() != source) return;
        focusRoot = owner->root;
        if (external || !CommandingTarget()) NotifyContextChanged(source);
    }

    Controls::CommandingContainer CommandingContainer::find_container(
        Xaml::DependencyObject current, Controls::ItemsControl& list)
    {
        while (current)
        {
            if (!list) list = current.try_as<Controls::ItemsControl>();
            if (auto container = current.try_as<Controls::CommandingContainer>()) return container;
            if (auto container = GetCommandingContainer(current)) return container;
            auto visual = current.try_as<Visual>();
            if (!visual) break;
            current = node(visual).visual_parent();
        }
        return nullptr;
    }

    void CommandingContainer::NotifyContextChanged(Xaml::DependencyObject const& target)
    {
        if (!Feature_CommandingImprovements::IsEnabled()) return;
        mux::runtime::CommandContext context{ target };
        if (auto container = find_container(target, context.list))
        {
            auto impl = get_self<CommandingContainer>(container);
            impl->m_target = target;
            impl->m_list = context.list;
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::CommandingContainer,
                Controls::CommandingContextChangedEventArgs>;
            impl->raise<Handler>(L"Microsoft.UI.Xaml.Controls.CommandingContainer.ContextChanged",
                container, make<CommandingContextChangedEventArgs>(context));
        }
    }

    mux::runtime::CommandContext CommandingContainer::focused_context()
    {
        if (!Feature_CommandingImprovements::IsEnabled()) return {};
        auto root = focusRoot.get();
        if (!root) return {};
        auto owner = get_self<Xaml::implementation::XamlRoot>(root)->host;
        if (!owner || owner->closing) return {};
        Controls::ItemsControl list{ nullptr };
        if (auto container = find_container(owner->focused.get(), list))
        {
            auto impl = get_self<CommandingContainer>(container);
            return { impl->m_target.get(), impl->m_list.get() };
        }
        return {};
    }
}

namespace mux::runtime
{
    CommandContext focused_command_context()
    {
        return xaml::Controls::implementation::CommandingContainer::focused_context();
    }
}
