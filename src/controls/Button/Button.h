// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ButtonBase.g.h"

class CButtonBase;

namespace DirectUI
{
    class __declspec(novtable) __declspec(uuid("17182bd4-1444-4239-bca2-8b91ee62e565")) Button : public ButtonBase
    {
        BEGIN_INTERFACE_MAP(Button, ButtonBase)
            INTERFACE_ENTRY(Button, xaml_controls::IButton)
        END_INTERFACE_MAP(Button, ButtonBase)

    public:
        KnownTypeIndex GetTypeIndex() const override { return KnownTypeIndex::Button; }
        static constexpr KnownTypeIndex GetTypeIndexStatic() { return KnownTypeIndex::Button; }

        static Button* FromInterfaceNoRef(_In_opt_ xaml_controls::IButton* value);

        _Check_return_ HRESULT get_Flyout(_Outptr_result_maybenull_ xaml_primitives::IFlyoutBase** value);
        _Check_return_ HRESULT put_Flyout(_In_opt_ xaml_primitives::IFlyoutBase* value);

        _Check_return_ HRESULT OnProcessKeyboardAcceleratorsImplLocal(_In_ xaml_input::IProcessKeyboardAcceleratorEventArgs* args);

    protected:
        HRESULT QueryInterfaceImpl(REFIID iid, _Outptr_ void** value) override;
        HRESULT GetRuntimeClassNameImpl(_Out_ HSTRING* className) override;
        virtual xaml_controls::IButton* GetButtonInterfaceNoRef() = 0;

        _Check_return_ HRESULT ChangeVisualState(bool useTransitions) override;
        _Check_return_ HRESULT OnClick() override;

        IFACEMETHOD(OnCreateAutomationPeer)(_Outptr_ xaml_automation_peers::IAutomationPeer** returnValue) override;
        IFACEMETHOD(OnPointerCanceled)(_In_ xaml_input::IPointerRoutedEventArgs* args) override;
        IFACEMETHOD(OnPointerCaptureLost)(_In_ xaml_input::IPointerRoutedEventArgs* args) override;
        IFACEMETHOD(OnPointerExited)(_In_ xaml_input::IPointerRoutedEventArgs* args) override;

        virtual _Check_return_ HRESULT OpenAssociatedFlyout();

    private:
        friend class ::CButtonBase;
        bool m_suppressFlyoutOpening = false;
    };
}
