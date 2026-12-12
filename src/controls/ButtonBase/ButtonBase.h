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
    CButtonBase(_In_ CCoreServices *pCore)
        : CContentControl(pCore)
    {
        SetIsCustomType();
    }

    ~CButtonBase() override = default;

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

    KnownTypeIndex GetTypeIndex() const override
    {
        return KnownTypeIndex::ButtonBase;
    }

    XUINT32 ParticipatesInManagedTreeInternal() override
    {
        return PARTICIPATES_IN_MANAGED_TREE;
    }

private:
    InputState m_inputState;
};
