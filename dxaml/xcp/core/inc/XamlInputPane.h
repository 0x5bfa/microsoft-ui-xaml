// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <cstdint>
#include <sal.h>
#include <winerror.h>

class CUIElement;
namespace DirectUI { enum class InputPaneState : uint8_t; }

namespace XamlInputPane
{
    _Check_return_ HRESULT NotifyInputPaneStateChange(_In_ CUIElement* nativeTarget, _In_ DirectUI::InputPaneState inputPaneState, _In_ XRECTF inputPaneBounds);

    _Check_return_ HRESULT ApplyInputPaneTransition(_In_ CUIElement* nativeTarget, _In_ bool fEnableThemeTransition);
}
