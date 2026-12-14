// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"
#include "Controls.ItemCollectionTransitionProvider.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemCollectionTransitionProvider : mux::runtime::Tracked<ItemCollectionTransitionProvider,
        ItemCollectionTransitionProviderT<ItemCollectionTransitionProvider, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Transition = Controls::ItemCollectionTransition;
        using Transitions = winrt::Windows::Foundation::Collections::IVector<Transition>;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::ItemCollectionTransitionProvider,
            Controls::ItemCollectionTransitionCompletedEventArgs>;
        using Timer = UI::Dispatching::DispatcherQueueTimer;
        ~ItemCollectionTransitionProvider();
        bool ShouldAnimate(Transition const& value) { return overridable().ShouldAnimateCore(value); }
        void QueueTransition(Transition const&);
        event_token TransitionCompleted(Handler const& value) { return completed.add(value); }
        void TransitionCompleted(event_token const& token) noexcept { completed.remove(token); }
        void notify(Transition const&);

        // The public base is an extension point. Calling either override on the
        // unextended provider has the same E_NOTIMPL contract as the original API.
        virtual bool ShouldAnimateCore(Transition const&) { throw hresult_error(E_NOTIMPL); }
        virtual void StartTransitions(Transitions const&) { throw hresult_error(E_NOTIMPL); }

    private:
        struct Entry
        {
            Entry(mux::runtime::Lifetime& owner, Transition const& transition, bool animate) :
                value(owner), animate(animate) { value.set(transition); }
            mux::runtime::tracker_ref<Transition> value;
            bool animate;
        };
        using Batch = std::vector<std::unique_ptr<Entry>>;
        void render();
        Batch pending;
        std::map<Timer, Batch> inFlight;
        mux::runtime::CollectionEvent<Handler> completed{ tracking };
        Media::CompositionTarget::Rendering_revoker rendering;
    };
}
