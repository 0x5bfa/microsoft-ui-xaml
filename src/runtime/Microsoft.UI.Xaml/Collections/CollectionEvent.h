// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/lifetime/Lifetime.h"

namespace mux::runtime
{
    struct VectorChangeArgs : winrt::implements<VectorChangeArgs,
        winrt::Windows::Foundation::Collections::IVectorChangedEventArgs>
    {
        using Change = winrt::Windows::Foundation::Collections::CollectionChange;
        VectorChangeArgs(Change action, uint32_t index) : action(action), index(index) {}
        Change CollectionChange() { return action; }
        uint32_t Index() { return index; }
        Change action;
        uint32_t index;
    };

    template<class Handler>
    struct CollectionEvent
    {
        explicit CollectionEvent(Lifetime& lifetime) : owner(lifetime) {}
        winrt::event_token add(Handler const& handler)
        {
            owner.check_thread();
            if (!handler) throw winrt::hresult_invalid_argument();
            auto slot = std::make_unique<tracker_ref<Handler>>(owner);
            slot->set(handler);
            auto token = ++next;
            handlers.emplace(token, std::move(slot));
            return { token };
        }
        void remove(winrt::event_token token) noexcept { handlers.erase(token.value); }
        template<class Sender, class Args> void notify(Sender const& sender, Args const& args)
        {
            // A handler may revoke itself or attach another handler during delivery.
            std::vector<Handler> pending;
            for (auto& [_, slot] : handlers) pending.push_back(slot->get());
            for (auto const& handler : pending) handler(sender, args);
        }
    private:
        Lifetime& owner;
        int64_t next{};
        std::map<int64_t, std::unique_ptr<tracker_ref<Handler>>> handlers;
    };
}
