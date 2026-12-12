// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <cstdint>
#include <sal.h>
#include <winerror.h>

class CControl;
class CDependencyObject;
class CStyle;
class VisualStateToken;
namespace DirectUI { enum class ApplicationHighContrastAdjustment; }
namespace DirectUI { enum class FocusVisualKind : uint8_t; }
namespace Theming { enum class Theme : uint8_t; }

namespace XamlControlAppearance
{
    _Check_return_ HRESULT Control_UpdateVisualState(_In_ CDependencyObject* nativeTarget, _In_ bool fUseTransitions);

    _Check_return_ HRESULT Control_UpdateEngagementState(_In_ CControl* nativeTarget, _In_ bool fEngage);

    _Check_return_ HRESULT Control_GetBuiltInStyle(_In_ CDependencyObject* nativeTarget, _Out_ CStyle** nativeStyle);

    _Check_return_ HRESULT VisualStateManager_CustomVSMGoToState(_In_ CDependencyObject* pControl, _In_ VisualStateToken token, _In_ int groupIndex, _In_ bool useTransitions, _Out_ bool* bSucceeded);

    _Check_return_ HRESULT GetApplicationHighContrastAdjustment(_Out_ DirectUI::ApplicationHighContrastAdjustment* pApplicationHighContrastAdjustment);

    _Check_return_ HRESULT LoadThemeResources();

    _Check_return_ HRESULT IsAnimationEnabled(_Out_ bool* pIsAnimationEnabled);

    DirectUI::FocusVisualKind GetFocusVisualKind();

    Theming::Theme GetApplicationRequestedTheme();
}
