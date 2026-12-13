// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Composition.Interactions.h>
#include "Microsoft.UI.Private.Controls.ScrollViewerIRefreshInfoProviderAdapter.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    // The adapter and the container use the same breadth-first search limit.
    template<typename T> T find_refresh_source(Xaml::UIElement const& root)
    {
        using Tree = Xaml::Media::VisualTreeHelper;
        if (!root) throw hresult_invalid_argument();
        std::vector<Xaml::DependencyObject> level{ root };
        for (int depth = 0; depth <= 10 && !level.empty(); ++depth)
        {
            std::vector<Xaml::DependencyObject> children;
            for (auto const& item : level)
            {
                if (auto result = item.try_as<T>()) return result;
                if (depth == 10) continue;
                auto count = Tree::GetChildrenCount(item);
                for (int32_t index = 0; index < count; ++index) children.push_back(Tree::GetChild(item, index));
            }
            level.swap(children);
        }
        return nullptr;
    }

    struct ScrollViewerIRefreshInfoProviderAdapter : mux::runtime::Tracked<ScrollViewerIRefreshInfoProviderAdapter,
        ScrollViewerIRefreshInfoProviderAdapterT<ScrollViewerIRefreshInfoProviderAdapter,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Direction = Xaml::Controls::RefreshPullDirection;
        using Viewer = Xaml::Controls::ScrollViewer;
        using Element = Xaml::UIElement;
        using Size = winrt::Windows::Foundation::Size;
        using Tracker = UI::Composition::Interactions::InteractionTracker;

        ScrollViewerIRefreshInfoProviderAdapter(Direction const&, IAdapterAnimationHandler const&);
        ~ScrollViewerIRefreshInfoProviderAdapter();
        IRefreshInfoProvider Adapt(Viewer const&, Size const&);
        IRefreshInfoProvider AdaptFromTree(Element const&, Size const&);
        void SetAnimations(Element const&);

    private:
        void detach() noexcept;
        void attach_input();
        void pressed(Xaml::Input::PointerRoutedEventArgs const&);
        bool at_edge();
        Element content();
        void refresh_started();
        void refresh_completed();
        void follow_tracker();
        void animate_to(float ratio);
        bool vertical() const;
        bool far_edge() const;
        Direction direction;
        mux::runtime::tracker_ref<IAdapterAnimationHandler> handler{ tracking };
        mux::runtime::tracker_ref<Viewer> viewer{ tracking };
        mux::runtime::tracker_ref<IRefreshInfoProvider> provider{ tracking };
        weak_ref<Element> visualizer, animatedContent;
        weak_ref<Viewer> eventSource;
        Tracker tracker{ nullptr };
        UI::Composition::Interactions::VisualInteractionSource source{ nullptr };
        UI::Composition::CompositionScopedBatch batch{ nullptr };
        UI::Composition::CompositionScopedBatch::Completed_revoker batchDone;
        Viewer::Loaded_revoker loaded;
        Viewer::ViewChanging_revoker changing;
        Viewer::DirectManipulationCompleted_revoker manipulationCompleted;
        IRefreshInfoProvider::RefreshStarted_revoker started;
        IRefreshInfoProvider::RefreshCompleted_revoker completed;
        event_token pointer{};
    };
}
