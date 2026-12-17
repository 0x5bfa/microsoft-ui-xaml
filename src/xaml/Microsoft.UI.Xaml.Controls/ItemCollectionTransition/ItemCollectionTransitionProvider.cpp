// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransitionProvider.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransitionProgress.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransitionCompletedEventArgs.h"
#include <winrt/Windows.UI.ViewManagement.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_ITEMCOLLECTIONTRANSITIONPROVIDER
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.cpp"
#undef WINUI_XAML_ITEMCOLLECTIONTRANSITIONPROVIDER

#define WINUI_XAML_ITEMCOLLECTIONTRANSITIONPROVIDER
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransitionProgress.cpp"
#undef WINUI_XAML_ITEMCOLLECTIONTRANSITIONPROVIDER

    ItemCollectionTransitionProvider::~ItemCollectionTransitionProvider()
    {
        for (auto const& batch : inFlight) batch.first.Stop();
    }

    void ItemCollectionTransitionProvider::notify(Transition const& value)
    {
        completed.notify(get_strong().as<Controls::ItemCollectionTransitionProvider>(),
            make<ItemCollectionTransitionCompletedEventArgs>(value));
    }

    void ItemCollectionTransitionProvider::QueueTransition(Transition const& value)
    {
        tracking.check_thread();
        if (!value) throw hresult_invalid_argument();
        bool animate = winrt::Windows::UI::ViewManagement::UISettings().AnimationsEnabled() && ShouldAnimate(value);
        if (pending.empty())
            rendering = Media::CompositionTarget::Rendering(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->render();
            });
        pending.push_back(std::make_unique<Entry>(tracking, value, animate));
    }

    void ItemCollectionTransitionProvider::render()
    {
        // Detach the batch first. Transitions queued by either callback belong to
        // the next frame, even if StartTransitions completes a removal synchronously.
        rendering.revoke();
        Batch batch;
        batch.swap(pending);
        auto animated = single_threaded_vector<Transition>();
        for (auto const& entry : batch)
            if (entry->animate) animated.Append(entry->value.get());
        if (animated.Size()) overridable().StartTransitions(animated);

        bool keepAlive = false;
        for (auto const& entry : batch)
        {
            auto value = entry->value.get();
            if (value.HasStarted()) keepAlive = true;
            else notify(value);
        }
        if (!keepAlive) return;

        // Progress deliberately refers weakly to its transition. Keep this batch
        // alive independently of any new frame until animations have had time to finish.
        auto timer = tracking.dispatcher().CreateTimer();
        timer.Interval(std::chrono::seconds(5));
        timer.IsRepeating(false);
        timer.Tick([weak = get_weak()](Timer const& sender, auto const&)
        {
            if (auto owner = weak.get()) owner->inFlight.erase(sender);
        });
        inFlight.emplace(timer, std::move(batch));
        timer.Start();
    }

    bool ItemCollectionTransitionProvider::ShouldAnimate(Transition const& value) { return overridable().ShouldAnimateCore(value); }

    event_token ItemCollectionTransitionProvider::TransitionCompleted(Handler const& value) { return completed.add(value); }

    void ItemCollectionTransitionProvider::TransitionCompleted(event_token const& token) noexcept { completed.remove(token); }

    bool ItemCollectionTransitionProvider::ShouldAnimateCore(Transition const&) { throw hresult_error(E_NOTIMPL); }

    void ItemCollectionTransitionProvider::StartTransitions(Transitions const&) { throw hresult_error(E_NOTIMPL); }
}
