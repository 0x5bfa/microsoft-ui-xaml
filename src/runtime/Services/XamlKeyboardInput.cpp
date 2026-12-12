// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlKeyboardInput.h"
#include <UIElement.g.h>
#include <KeyboardAccelerator.g.h>
#include <InteractionCollection.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlKeyboardInput
{
    _Check_return_ HRESULT RaiseProcessKeyboardAccelerators(
        _In_ CUIElement* pUIElement,
        _In_ wsy::VirtualKey key,
        _In_ wsy::VirtualKeyModifiers keyModifiers,
        _Out_ BOOLEAN *pHandled,
        _Out_ BOOLEAN *pHandledShouldNotImpedeTextInput)
    {
        return DirectUI::UIElement::RaiseProcessKeyboardAcceleratorsStatic(pUIElement, key, keyModifiers, pHandled, pHandledShouldNotImpedeTextInput);
    }

    _Check_return_ HRESULT KeyboardAccelerator_RaiseKeyboardAcceleratorInvoked(
        _In_ CKeyboardAccelerator* pNativeAccelerator,
        _In_ CDependencyObject* pElement,
        _Out_ BOOLEAN *pIsHandled)
    {
        return DirectUI::KeyboardAccelerator::RaiseKeyboardAcceleratorInvoked(pNativeAccelerator, pElement, pIsHandled);
    }

    _Check_return_ HRESULT KeyboardAccelerator_SetToolTip(
        _In_ CKeyboardAccelerator* pNativeAccelerator,
        _In_ CDependencyObject* pParentControl)
    {
        return DirectUI::KeyboardAccelerator::SetToolTip(pNativeAccelerator, pParentControl);
    }

#if WI_IS_FEATURE_PRESENT(Feature_Xaml2018)
    _Check_return_ HRESULT InteractionCollection_HasInteractionForEvent(KnownEventIndex eventId, _In_ CUIElement* sender, _Out_ bool& hasInteraction)
    {
        return DirectUI::InteractionCollection::HasInteractionForEvent(eventId, sender, hasInteraction);
    }

    _Check_return_ HRESULT InteractionCollection_DispatchInteraction(KnownEventIndex eventId, _In_ CUIElement* sender, _In_ CEventArgs* args)
    {
        return DirectUI::InteractionCollection::DispatchInteraction(eventId, sender, args);
    }
#endif
}
