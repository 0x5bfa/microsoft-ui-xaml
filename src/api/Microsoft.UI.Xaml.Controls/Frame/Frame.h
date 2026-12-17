// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "NavigationState.h"
#include "Controls.Frame.mux.g.h"
#include <list>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Frame : generated::FrameT<Frame>
    {
        using Type = mux::runtime::TypeName;
        using Entry = Navigation::PageStackEntry;
        using Mode = Navigation::NavigationMode;
        using Transition = Media::Animation::NavigationTransitionInfo;
        using Options = Navigation::FrameNavigationOptions;
        using History = mux::runtime::navigation::History;
        using Stack = winrt::Windows::Foundation::Collections::IVector<Entry>;

        static int32_t DefaultCacheSize() { return 10; }
        static bool DefaultIsNavigationStackEnabled() { return true; }
        Object initial(Property const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnApplyTemplate() override;

        bool Navigate(Type const& type, Object const& parameter = nullptr, Transition const& info = nullptr);
        bool NavigateToType(Type const&, Object const&, Options const&);
        void GoBack(Transition const& info = nullptr);
        void GoForward();
        hstring GetNavigationState();
        void SetNavigationState(hstring const& state, bool suppressNavigate = false);
        event_token NavigationFailed(Navigation::NavigationFailedEventHandler const&);
        void NavigationFailed(event_token const&) noexcept;

        // NavigationThemeTransition uses the transition of the page being
        // left on Back and the destination entry on New and Forward.
        Transition navigation_transition() { return transition.get(); }
        Mode navigation_mode() const { return mode; }
        bool initial_page() { return BackStack().Size() == 0; }
        void set_navigation_transition(Transition const&);

    private:
        struct Part
        {
            weak_ref<Primitives::ButtonBase> button;
            event_token token{};
            void detach();
        };
        Part previous, next;

        bool navigating{}, pending{}, changingStacks{};
        Mode mode{ Mode::New };
        mux::runtime::tracker_ref<Entry> current{ tracking };
        mux::runtime::tracker_ref<Transition> transition{ tracking };
        std::map<hstring, mux::runtime::tracker_ref<Controls::Page>> cache;
        std::list<hstring> transient;

        Controls::Page load(Entry const&);
        void trim_cache();
        void evict(hstring const&);
        bool navigate_new(Type const&, Object const&, Transition const&, bool);
        bool navigate(Entry const&, Mode, bool);
        bool notify_navigating(Entry const&, Mode);
        void change_content(Entry const&, Mode, bool);
        void notify_page(bool saving);
        Stack create_stack(bool back);
        History history();
        void set_history(History const& before, History const& after);
        void update_owners(std::vector<Entry> const& removed, History const& after);
        void update_source(Type const& type);
        void update_availability(History const&);
        void commit(Entry const&, Mode);
    };
}
