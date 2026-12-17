// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Private.Controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingScrollAnimationStartingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingScrollCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingZoomAnimationStartingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingZoomCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingScrollStartingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingZoomStartingEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using Hooks = UI::Private::Controls::implementation::ScrollPresenterTestHooks;
    namespace interactions = UI::Composition::Interactions;
    using namespace interactions;
    using State = ScrollingInteractionState;
    using Float3 = winrt::Windows::Foundation::Numerics::float3;

    // InteractionTracker owns its callbacks. The visual tree owns the presenter.
    struct ScrollTrackerOwner : implements<ScrollTrackerOwner, IInteractionTrackerOwner>
    {
        explicit ScrollTrackerOwner(weak_ref<ScrollPresenter> const& value) : owner(value) {}
        void ValuesChanged(InteractionTracker const&, InteractionTrackerValuesChangedArgs const& args)
        {
            if (auto view = owner.get())
            {
                auto position = args.Position();
                view->apply(position.x, position.y, args.Scale());
                if (view->State() == State::Idle) view->finish(args.RequestId(), true);
            }
        }
        void RequestIgnored(InteractionTracker const&, InteractionTrackerRequestIgnoredArgs const& args)
        {
            if (auto view = owner.get()) view->finish(args.RequestId(), false, ScrollPresenter::Result::Ignored);
        }
        void InteractingStateEntered(InteractionTracker const&, InteractionTrackerInteractingStateEnteredArgs const&)
        {
            if (auto view = owner.get())
            {
                view->finish(INT32_MAX, true, ScrollPresenter::Result::Interrupted);
                view->transition(State::Interaction);
            }
        }
        void InertiaStateEntered(InteractionTracker const&, InteractionTrackerInertiaStateEnteredArgs const&)
        {
            if (auto view = owner.get()) view->transition(State::Inertia);
        }
        void IdleStateEntered(InteractionTracker const& tracker, InteractionTrackerIdleStateEnteredArgs const& args)
        {
            if (auto view = owner.get())
            {
                auto position = tracker.Position();
                view->apply(position.x, position.y, tracker.Scale());
                view->transition(State::Idle);
                view->finish(args.RequestId(), true);
            }
        }
        void CustomAnimationStateEntered(InteractionTracker const&, InteractionTrackerCustomAnimationStateEnteredArgs const&)
        {
            if (auto view = owner.get()) view->transition(State::Animation);
        }
    private:
        weak_ref<ScrollPresenter> owner;
    };

#define WINUI_XAML_FROM_SCROLLINTERACTION_1
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.cpp"
#undef WINUI_XAML_FROM_SCROLLINTERACTION_1

    static bool animated(ScrollingAnimationMode mode)
    {
        if (mode != ScrollingAnimationMode::Auto) return mode == ScrollingAnimationMode::Enabled;
        if (auto value = Hooks::IsAnimationsEnabledOverride()) return value.Value();
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        return enabled != FALSE;
    }

#define WINUI_XAML_FROM_SCROLLINTERACTION_2
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.cpp"
#undef WINUI_XAML_FROM_SCROLLINTERACTION_2
}
