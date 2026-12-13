// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Private.Controls.h>
#include "Controls.RefreshVisualizer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // The provider is a private interface on the same public visualizer.
    template<class D>
    struct RefreshVisualizer_base<D, Control> :
        RefreshVisualizer_base<D, Control, UI::Private::Controls::IRefreshVisualizerPrivate> {};

    struct RefreshVisualizer : generated::RefreshVisualizerT<RefreshVisualizer>
    {
        using Provider = UI::Private::Controls::IRefreshInfoProvider;
        using Status = Controls::RefreshVisualizerState;
        using Direction = Controls::RefreshPullDirection;

        RefreshVisualizer();
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void RequestRefresh();
        Provider InfoProvider() { return GetValue(InfoProviderProperty()).try_as<Provider>(); }
        void InfoProvider(Provider const& value) { update(InfoProviderDescriptor, Source::Local, value); }
        void SetInternalPullDirection(Direction const&);

    private:
        void set_state(Status);
        void provider_changed(Provider const&);
        void interaction_changed(bool);
        void ratio_changed(double);
        void present_content();
        void update_content();
        float starting_angle();
        void detach_content();

        weak_ref<Controls::Panel> panel;
        weak_ref<Visual> indicator;
        Provider::IsInteractingForRefreshChanged_revoker interactingChanged;
        Provider::InteractionRatioChanged_revoker ratioChanged;
        Xaml::FrameworkElement::SizeChanged_revoker sizeChanged;
        Direction direction{ Direction::TopToBottom };
        double executionRatio{ 0.8 }, interactionRatio{};
        bool interacting{};
    };
}
