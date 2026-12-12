// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlInputPane.h"
#include <UIElement.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlInputPane
{
    _Check_return_ HRESULT NotifyInputPaneStateChange(_In_ CUIElement* nativeTarget, _In_ DirectUI::InputPaneState inputPaneState, _In_ XRECTF inputPaneBounds)
    {
        return DirectUI::UIElement::NotifyInputPaneStateChange(nativeTarget, inputPaneState, inputPaneBounds);
    }

    _Check_return_ HRESULT ApplyInputPaneTransition(_In_ CUIElement* nativeTarget, _In_ bool fEnableThemeTransition)
    {
        return DirectUI::UIElement::ApplyInputPaneTransition(nativeTarget, fEnableThemeTransition);
    }
}
