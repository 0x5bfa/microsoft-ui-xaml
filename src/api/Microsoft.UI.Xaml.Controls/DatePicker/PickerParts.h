// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <array>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::picking
{
    using Names = std::array<wchar_t const*, 3>;
    using Labels = std::array<hstring, 3>;

    struct Parts
    {
        using Object = mux::runtime::Object;
        using Values = std::vector<Object>;
        Controls::StackPanel build(Names const& fields);
        void attach(Controls::Control const&, Names const&, std::function<void()> const& open,
            std::function<void(int, int)> const& select);
        void detach();
        void header(Object const&, Xaml::DataTemplate const&, bool left);
        void display(hstring const& pattern, Names const& tokens, Labels const& labels,
            std::array<bool, 3> const& visible, Controls::Orientation, bool selected);
        bool has_selector(int field) const;
        bool updating() const { return filling; }
        void options(int field, Values values, int index);
        bool shortcut(Input::KeyRoutedEventArgs const& args) const;
        weak_ref<Primitives::ButtonBase> button;

    private:
        weak_ref<Controls::StackPanel> layout, row;
        weak_ref<Controls::ContentPresenter> presenter;
        std::array<weak_ref<Controls::TextBlock>, 3> text;
        std::array<weak_ref<Primitives::Selector>, 3> selectors;
        std::array<weak_ref<Primitives::LoopingSelector>, 3> wheels;
        std::array<event_token, 3> subscriptions{};
        event_token click{};
        bool filling{};
    };

    template<class T> void header(Parts& parts, T& owner, bool transitions)
    {
        bool left = false;
#ifdef MUX_PRERELEASE
        left = owner.HeaderPlacement() == Controls::ControlHeaderPlacement::Left;
#endif
        parts.header(owner.Header(), owner.HeaderTemplate(), left);
        auto control = owner.self().template as<Controls::Control>();
        Xaml::VisualStateManager::GoToState(control, owner.IsEnabled() ? L"Normal" : L"Disabled", transitions);
        Xaml::VisualStateManager::GoToState(control, left ? L"LeftHeader" : L"TopHeader", transitions);
    }
}
