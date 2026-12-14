// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragConnection.h"
#include "runtime/Microsoft.UI.Xaml/DragEventArgs/DragEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/DragUIOverride/DragUIOverride.mux.h"
#include "runtime/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/Bubbling.h"

namespace mux::runtime::drag
{
    using namespace winrt;
    using Node = xaml::implementation::UIElement;
    using Info = platform::DragInfo;
    using Override = platform::DragUIOverride;
    enum class Action { Enter, Over, Leave, Drop };

    // A manager can have concurrent drags. Hit testing, deferrals and the accepted
    // operation belong to one request, never to the island or the input pointer.
    struct Target : implements<Target, platform::IDropOperationTarget>
    {
        explicit Target(std::weak_ptr<Host> const& value) : owner(value) {}

        Operation EnterAsync(Info const& info, Override const& visual)
        {
            return update(info, visual, Action::Enter);
        }

        Operation OverAsync(Info const& info, Override const& visual)
        {
            return update(info, visual, Action::Over);
        }

        Operation DropAsync(Info const& info)
        {
            return update(info, feedback, Action::Drop);
        }

        winrt::Windows::Foundation::IAsyncAction LeaveAsync(Info info)
        {
            auto lifetime = get_strong();
            if (auto previous = over.get()) co_await send(previous, Action::Leave, info);
            over = {};
            accepted = Result::None;
            feedback = nullptr;
        }

    private:
        Visual hit(Point position) const
        {
            auto host = owner.lock();
            if (!host || host->closing || !host->root) return nullptr;
            auto scope = host->overlays.empty() ? host->root.Content() : host->overlays.back().presenter.as<Visual>();
            if (!scope) return nullptr;
            auto target = Node::node(scope).hit(position.X, position.Y);
            if (host->overlays.empty() && popups::pointer(*host, PointerAction::Move, position, target)) return nullptr;
            if (target)
                for (auto const& candidate : route(target))
                    if (candidate.AllowDrop()) return candidate;
            return nullptr;
        }

        Operation update(Info info, Override visual, Action action)
        {
            auto lifetime = get_strong();
            auto target = hit(info.Position());
            auto previous = over.get();
            if (target != previous)
            {
                if (previous) co_await send(previous, Action::Leave, info);
                over = make_weak(target);
                accepted = Result::None;
            }
            feedback = visual;
            if (!target) co_return Result::None;
            if (target != previous || action == Action::Enter)
                accepted = co_await send(target, Action::Enter, info);
            if (action != Action::Enter)
            {
                if (target != hit(info.Position())) co_return Result::None;
                accepted = co_await send(target, action, info);
            }
            if (action == Action::Drop)
            {
                over = {};
                feedback = nullptr;
            }
            co_return accepted;
        }

        Operation send(Visual target, Action action, Info info)
        {
            auto args = make_self<xaml::implementation::DragEventArgs>();
            args->original.set(target);
            args->view.set(info.Data());
            args->position = info.Position();
            args->flags = static_cast<Modifiers>(info.Modifiers());
            args->allowed = info.AllowedOperations();
            args->accepted = accepted;
            if (feedback)
            {
                auto visual = make_self<xaml::implementation::DragUIOverride>();
                visual->content = feedback;
                args->visual.set(visual.as<xaml::DragUIOverride>());
            }
            auto value = args.as<xaml::DragEventArgs>();
            bubble(target, [&](Node& node)
            {
                switch (action)
                {
                case Action::Enter: node.dispatch_DragEnter(value); break;
                case Action::Leave: node.dispatch_DragLeave(value); break;
                case Action::Over: node.dispatch_DragOver(value); break;
                case Action::Drop: node.dispatch_Drop(value); break;
                }
            });
            co_await args->pending->finish();
            co_return args->accepted & args->allowed;
        }

        std::weak_ptr<Host> owner;
        weak_ref<Visual> over;
        Override feedback{ nullptr };
        Result accepted{};
    };

    struct Connection
    {
        platform::DragDropManager manager{ nullptr };
        event_token requested{};

        ~Connection()
        {
            if (requested) manager.TargetRequested(requested);
        }
    };

    std::shared_ptr<Connection> listen(std::weak_ptr<Host> const& owner, winrt::Microsoft::UI::Content::ContentIsland const& island)
    {
        auto connection = std::make_shared<Connection>();
        connection->manager = platform::DragDropManager::GetForIsland(island);
        if (!connection->manager) return {};
        connection->requested = connection->manager.TargetRequested([owner](auto const&, auto const& request)
        {
            if (auto host = owner.lock(); host && !host->closing)
                request.SetTarget(make<Target>(owner));
        });
        return connection;
    }
}
