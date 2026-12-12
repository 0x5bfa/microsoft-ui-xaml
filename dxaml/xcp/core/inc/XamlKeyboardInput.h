// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <FeatureFlags.h>
#include <NamespaceAliases.h>
#include <minwindef.h>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CEventArgs;
class CKeyboardAccelerator;
class CUIElement;
enum class KnownEventIndex : UINT16;
XAML_ABI_NAMESPACE_BEGIN
namespace Windows::System
{
    enum VirtualKey : int;
    enum VirtualKeyModifiers : unsigned int;
}
XAML_ABI_NAMESPACE_END

namespace XamlKeyboardInput
{
    _Check_return_ HRESULT RaiseProcessKeyboardAccelerators(
        _In_ CUIElement* pUIElement,
        _In_ wsy::VirtualKey key,
        _In_ wsy::VirtualKeyModifiers keyModifiers,
        _Out_ BOOLEAN *pHandled,
        _Out_ BOOLEAN *pHandledShouldNotImpedeTextInput);

    _Check_return_ HRESULT KeyboardAccelerator_RaiseKeyboardAcceleratorInvoked(
        _In_ CKeyboardAccelerator* pNativeAccelerator,
        _In_ CDependencyObject* pElement,
        _Out_ BOOLEAN *pIsHandled);

    _Check_return_ HRESULT KeyboardAccelerator_SetToolTip(
        _In_ CKeyboardAccelerator* pNativeAccelerator,
        _In_ CDependencyObject* pParentControl);

#if WI_IS_FEATURE_PRESENT(Feature_Xaml2018)
    _Check_return_ HRESULT InteractionCollection_HasInteractionForEvent(KnownEventIndex eventId, _In_ CUIElement* sender, _Out_ bool& hasInteraction);

    _Check_return_ HRESULT InteractionCollection_DispatchInteraction(KnownEventIndex eventId, _In_ CUIElement* sender, _In_ CEventArgs* args);
#endif
}
