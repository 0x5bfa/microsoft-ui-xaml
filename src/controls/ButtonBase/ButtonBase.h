// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ContentControl.h"
#include <DeclareMacros.h>
#include <Indexes.g.h>
#include <minxcptypes.h>
#include <windows.foundation.h>

class CButtonBase : public CContentControl
{
protected:
    explicit CButtonBase(_In_ CCoreServices* core, KnownTypeIndex type = KnownTypeIndex::ButtonBase)
        : CContentControl(core)
        , m_type(type)
    {
        SetIsCustomType();
    }

    ~CButtonBase() override = default;

    _Check_return_ HRESULT EnterImpl(_In_ CDependencyObject* namescopeOwner, _In_ EnterParams params) override;
    _Check_return_ HRESULT LeaveImpl(_In_ CDependencyObject* namescopeOwner, _In_ LeaveParams params) override;

public:
    struct InputState
    {
        ABI::Windows::Foundation::Point pointerPosition{};
        BOOLEAN m_bIsPointerCaptured{ FALSE };
        bool m_bIsSpaceOrEnterKeyDown{ false };
        bool m_bIsNavigationAcceptOrGamepadAKeyDown{ false };
        bool m_bIsPointerLeftButtonDown{ false };
        bool acceptsReturn{ false };
        bool shouldPerformActions{ false };
        bool handlesKeyboardInput{ true };
    };

    InputState& GetInputState() { return m_inputState; }

    static _Check_return_ HRESULT Create(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters);
    static _Check_return_ HRESULT CreateButton(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters);
    static _Check_return_ HRESULT CreateAppBarButton(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters);

    void SetFlyoutOpeningSuppressed(bool suppressed) { m_suppressFlyoutOpening = suppressed; }
    bool IsFlyoutOpeningSuppressed() const { return m_suppressFlyoutOpening; }

    KnownTypeIndex GetTypeIndex() const override
    {
        return m_type;
    }

    XUINT32 ParticipatesInManagedTreeInternal() override
    {
        return PARTICIPATES_IN_MANAGED_TREE;
    }

private:
    const KnownTypeIndex m_type;
    InputState m_inputState;
    bool m_suppressFlyoutOpening = false;
};
