// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void ItemsRepeater::set_provider(Provider const& provider)
    {
        if (transitions.get() == provider) return;
        completed.revoke();
        transitions.set(provider);
        if (provider)
            completed = provider.TransitionCompleted(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->finish_removal(args.Transition());
            });

        // Completions from the old provider can no longer reach us.
        std::vector<std::unique_ptr<Entry>> abandoned;
        abandoned.swap(removing);
        for (auto& entry : abandoned) release_element(std::move(entry));
    }

    void ItemsRepeater::finish_removal(Controls::ItemCollectionTransition const& transition)
    {
        if (transition.Operation() != Operation::Remove) return;
        auto found = std::find_if(removing.begin(), removing.end(),
            [&](auto const& entry) { return entry->removal.get() == transition; });
        if (found == removing.end()) return;
        auto entry = std::move(*found);
        removing.erase(found);
        release_element(std::move(entry));
        InvalidateArrange();
    }

    void ItemsRepeater::queue_transitions()
    {
        auto provider = transitions.get();
        auto reasons = std::exchange(changes, Trigger{});
        auto added = reasons & (Trigger::CollectionChangeAdd | Trigger::CollectionChangeReset | Trigger::LayoutTransition);
        std::vector<Controls::ItemCollectionTransition> pending;
        for (auto const& entry : entries)
        {
            auto element = entry->element.get();
            auto slot = node(element).layoutSlot;
            if (provider)
            {
                if (entry->prepared && added != Trigger{})
                    pending.push_back(make<ItemCollectionTransition>(provider, element, Operation::Add, added));
                else if (entry->slot && *entry->slot != slot)
                    pending.push_back(make<ItemCollectionTransition>(provider, element, Operation::Move,
                        reasons == Trigger{} ? Trigger::LayoutTransition : reasons, *entry->slot, slot));
            }
            entry->prepared = false;
            entry->slot = slot;
        }
        // ShouldAnimateCore is overridable. Do not iterate the realization list
        // while calling out to the application.
        for (auto const& value : pending) provider.QueueTransition(value);
    }
}
