// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.BreadcrumbBarItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct BreadcrumbBarItem : generated::BreadcrumbBarItemT<BreadcrumbBarItem>
    {
        BreadcrumbBarItem();
        ~BreadcrumbBarItem();
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool transitions) override;
        void invoke() override;
        void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) override;

        using PointerArgs = Input::PointerRoutedEventArgs;
        void OnPointerEntered(PointerArgs const&) override;
        void OnPointerMoved(PointerArgs const&) override;
        void OnPointerExited(PointerArgs const&) override;
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const&) override;
        void OnPointerCanceled(PointerArgs const&) override;
        void OnPointerCaptureLost(PointerArgs const&) override;

        void Prepare(Controls::BreadcrumbBar const&, int32_t index, bool last, bool dropdown);
        void Reset();
        void SetVisibleInSet(bool visible, int32_t position, int32_t size);
        Controls::Flyout EllipsisFlyout();
        void SetFactory(Xaml::IElementFactory const&, Visual const&);
        void Recycle(Xaml::ElementFactoryRecycleArgs const&);

    private:
        void DisconnectButton();
        bool Track(PointerArgs const&);
        void CancelPointer(PointerArgs const&);
        void UpdateButtonState(bool transitions);
        void AttachParts();

        weak_ref<Controls::BreadcrumbBar> m_owner;
        weak_ref<Controls::Button> m_button;
        mux::runtime::tracker_ref<Xaml::IElementFactory> m_factory{ tracking };
        mux::runtime::tracker_ref<Visual> m_factoryElement{ tracking };
        Controls::Button::Click_revoker m_click;
        int64_t m_pressedToken{}, m_overToken{}, m_enabledToken{};
        int32_t m_index{ -1 };
        uint32_t m_pointerId{};
        bool m_ellipsis{}, m_last{}, m_dropdown{}, m_pressed{}, m_over{}, m_hidden{};
    };
}
