// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemContainer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemContainer : generated::ItemContainerT<ItemContainer>
    {
        using Multi = Controls::ItemContainerMultiSelectMode;
        using SelectMode = Controls::ItemContainerUserSelectMode;
        using InvokeMode = Controls::ItemContainerUserInvokeMode;
        using Trigger = Controls::ItemContainerInteractionTrigger;
        using PointerArgs = Input::PointerRoutedEventArgs;
        static Multi DefaultMultiSelectMode() { return Multi::Auto; }
        static SelectMode DefaultCanUserSelect() { return SelectMode::Auto; }
        static InvokeMode DefaultCanUserInvoke() { return InvokeMode::Auto; }
        Visual default_content() override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void OnPointerEntered(PointerArgs const& e) override { pointer_over(e, true); }
        void OnPointerMoved(PointerArgs const& e) override { pointer_over(e, true); }
        void OnPointerExited(PointerArgs const& e) override { pointer_over(e, false); }
        void OnPointerCanceled(PointerArgs const& e) override { pointer_over(e, false); }
        void OnPointerCaptureLost(PointerArgs const& e) override { pointer_over(e, false); }
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const&) override;
        void OnTapped(Input::TappedRoutedEventArgs const&) override;
        void OnDoubleTapped(Input::DoubleTappedRoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        bool can_select() { return bool(CanUserSelect() & (SelectMode::Auto | SelectMode::UserCanSelect)); }
        bool can_invoke() { return bool(CanUserInvoke() & InvokeMode::UserCanInvoke); }
        bool invoke(Trigger, Object const&);
    private:
        void detach();
        void child_changed(Visual const&, Visual const&);
        void sync_check();
        void pointer_over(PointerArgs const&, bool);
        void mouse_over(bool);
        weak_ref<Controls::Panel> itemRoot;
        weak_ref<Controls::CheckBox> checkbox;
        Primitives::ToggleButton::Checked_revoker checked;
        Primitives::ToggleButton::Unchecked_revoker unchecked;
        std::optional<uint32_t> pointer;
        bool mouse{}, touch{}, pen{}, left{}, right{}, contact{};
    };
}
