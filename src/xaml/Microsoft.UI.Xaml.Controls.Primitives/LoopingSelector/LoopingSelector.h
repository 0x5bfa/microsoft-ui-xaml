// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.LoopingSelector.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct LoopingSelector : generated::LoopingSelectorT<LoopingSelector>
    {
        Peer OnCreateAutomationPeer() override;
        using Observable = winrt::Windows::Foundation::Collections::IObservableVector<Object>;
        ~LoopingSelector();
        static int32_t DefaultSelectedIndex() { return -1; }
        static bool DefaultShouldLoop() { return true; }
        static int32_t DefaultItemHeight() { return 44; }
        Visual default_content() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
    private:
        void select(int64_t, std::optional<Object> previous = std::nullopt);
        void update_rows();
        int32_t normalized(int64_t);
        weak_ref<Primitives::LoopingSelectorPanel> panel;
        event_token token{};
        bool changing{};
    };
}
