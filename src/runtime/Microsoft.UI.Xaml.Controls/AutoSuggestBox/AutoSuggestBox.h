// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AutoSuggestBox.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationControl.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AutoSuggestBox : validation::InputControl<Controls::AutoSuggestBox,
        generated::AutoSuggestBoxT<AutoSuggestBox, Controls::IInputValidationControl, Controls::IInputValidationControl2>, 499, 2332>
    {
        using Reason = Controls::AutoSuggestionBoxTextChangeReason;
        using List = Controls::Primitives::Selector;
        using KeyArgs = Input::KeyRoutedEventArgs;
        static double DefaultMaxSuggestionListHeight() { return INFINITY; }
        static bool DefaultUpdateTextOnSelect() { return true; }
        static bool DefaultAutoMaximizeSuggestionArea() { return true; }
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        Size ArrangeOverride(Size const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void items_changed(Change const&) override;
        void changing_root(bool) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnKeyDown(KeyArgs const&) override;
        void submit(Object const& chosen);
        List suggestions() { return list.get(); }
    private:
        void detach();
        void sync_editor();
        void sync_list();
        void query_button();
        void edit(hstring const&, Reason);
        void editor_changed();
        void deliver_change();
        void choose();
        void clear_choice();
        void clicked(Object const&);
        void show(bool);
        double position();
        void visibility();
        void corners();
        weak_ref<Controls::TextBox> editor;
        weak_ref<Controls::Button> query;
        weak_ref<Primitives::Popup> popup;
        weak_ref<Controls::Border> frame;
        mux::runtime::tracker_ref<List> list{ tracking };
        mux::runtime::tracker_ref<Controls::Flyout> flyout{ tracking };
        mux::runtime::tracker_ref<Controls::AutoSuggestBoxTextChangedEventArgs> pending{ tracking };
        UI::Dispatching::DispatcherQueueTimer timer{ nullptr };
        std::shared_ptr<void> generation;
        hstring typed, lastText;
        Reason reason{ Reason::UserInput };
        Rect candidate{};
        event_token changedToken{}, keyToken{}, loadedToken{}, candidateToken{}, buttonToken{};
        event_token selectionToken{}, clickToken{}, closedToken{}, listKeyToken{};
        bool ignoreSelection{}, editing{}, showing{}, above{}, suppressOpen{}, arranging{}, deferred{};
    };
}
