// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ConnectedAnimation.g.h"
#include <chrono>
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct ConnectedAnimation : mux::runtime::Tracked<ConnectedAnimation, ConnectedAnimationT<ConnectedAnimation, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Effect = Animation::ConnectedAnimation;
        using Config = Animation::ConnectedAnimationConfiguration;
        using Element = Xaml::UIElement;
        using List = winrt::Windows::Foundation::Collections::IIterable<Element>;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Effect, winrt::Windows::Foundation::IInspectable>;
        using Component = Animation::ConnectedAnimationComponent;
        using Custom = UI::Composition::ICompositionAnimationBase;
        using Visual = UI::Composition::Visual;
        using Point = winrt::Windows::Foundation::Point;
        using Vector = winrt::Windows::Foundation::Numerics::float3;
        explicit ConnectedAnimation(Element const&);
        bool TryStart(Element const& destination) { return TryStart(destination, nullptr); }
        bool TryStart(Element const&, List const&);
        void Cancel();
        void finish(bool completed);
        void SetAnimationComponent(Component, Custom const&);
        bool IsScaleAnimationEnabled() { return scale; }
        void IsScaleAnimationEnabled(bool value) { scale = value; }
        Config Configuration() { return config.get(); }
        void Configuration(Config const& value) { config.set(value); }
        event_token Completed(Handler const& value) { return completed.add(value); }
        void Completed(event_token const& token) noexcept { completed.remove(token); }
        mux::runtime::CollectionEvent<Handler> completed{ tracking };
        mux::runtime::tracker_ref<Config> config{ tracking };
        weak_ref<Animation::ConnectedAnimationService> service;
        weak_ref<Xaml::XamlRoot> root;
        UI::Composition::CompositionScopedBatch batch{ nullptr };
        event_token subscription{};
        Point origin{};
        Vector size{};
        bool scale{ true }, closed{};
        std::map<Component, Custom> components;
        std::vector<std::pair<weak_ref<Visual>, hstring>> targets;
        std::vector<std::pair<weak_ref<Visual>, Custom>> groups;
        std::chrono::steady_clock::time_point prepared = std::chrono::steady_clock::now();
    };
}
