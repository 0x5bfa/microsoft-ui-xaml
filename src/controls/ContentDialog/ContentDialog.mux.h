// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ContentDialog.mux.g.h"
#include <coroutine>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentDialog : generated::ContentDialogT<ContentDialog>
    {
        using Result = ContentDialogResult;
        using Placement = ContentDialogPlacement;
        using ButtonKind = ContentDialogButton;
        using ButtonPart = Primitives::ButtonBase;
        using Operation = winrt::Windows::Foundation::IAsyncOperation<Result>;
        using Key = mux::runtime::Key;
        using Modifiers = mux::runtime::Modifiers;

        ContentDialog();
        static bool DefaultIsPrimaryButtonEnabled() { return true; }
        static bool DefaultIsSecondaryButtonEnabled() { return true; }
        Operation ShowAsync() { return ShowAsync(Placement::Popup); }
        Operation ShowAsync(Placement);
        void Hide();
        void changing_root(bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void update_state(bool) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Xaml::Thickness inset() override { return {}; }
        void paint(Surface&, Rect const&, double) override;
        Peer OnCreateAutomationPeer() override;
        bool showing() const { return visible; }
        bool is_in_place() const { return inPlace; }
        bool is_closing() const { return closing; }
        hstring automation_name();

    private:
        struct Request
        {
            Result result{};
            std::exception_ptr error;
            std::coroutine_handle<> resume;
            bool ready{};
        };
        struct Wait
        {
            Request& request;
            bool await_ready() const noexcept { return request.ready; }
            void await_suspend(std::coroutine_handle<> continuation) noexcept { request.resume = continuation; }
            void await_resume() const noexcept {}
        };
        struct Part
        {
            weak_ref<ButtonPart> button;
            ButtonPart::Click_revoker click;
        };

        Operation show(Placement, std::shared_ptr<Request>);
        void open(Placement);
        void finish_open();
        bool watch_state(bool);
        void transplant(Primitives::Popup const&);
        void click(ButtonKind);
        void close(Result);
        void begin_close(Result);
        bool animate(bool, Result);
        void finish(Result, std::exception_ptr error = {});
        void focus_initial();
        bool handle_key(Key, Modifiers);
        void accelerators(Input::ProcessKeyboardAcceleratorEventArgs const&);
        void update_automation();
        void update_brushes();
        void update_buttons(bool);
        void command_changed(ButtonKind, Object const&, Object const&);
        Input::ICommand command(ButtonKind);
        Object parameter(ButtonKind);
        ButtonPart button(ButtonKind);
        void announce(bool);

        std::shared_ptr<Request> pending;
        weak_ref<Xaml::XamlRoot> ownerRoot;
        weak_ref<Visual> previousFocus;
        mux::runtime::tracker_ref<Primitives::Popup> popup{ tracking };
        weak_ref<Controls::Border> container;
        weak_ref<Element> layout;
        weak_ref<Element> background;
        weak_ref<Element> title;
        weak_ref<Element> body;
        weak_ref<Controls::Grid> commands;
        Part parts[3];
        Visual::KeyDown_revoker keyDown;
        Visual::KeyUp_revoker keyUp;
        Visual::ProcessKeyboardAccelerators_revoker processing;
        Visual::GotFocus_revoker gotFocus;
        Visual::LostFocus_revoker lostFocus;
        Xaml::VisualStateGroup::CurrentStateChanged_revoker stateChanged;
        bool inPlace{}, transplanted{}, visible{}, opened{}, clicking{}, closing{}, ending{}, finishing{}, processingKeys{};
    };
}
