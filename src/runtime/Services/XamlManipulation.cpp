// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlManipulation.h"
#include <UIElement.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlManipulation
{
    _Check_return_ HRESULT OnDirectManipulationDraggingStarted(_In_ CUIElement* nativeTarget)
    {
        return DirectUI::UIElement::OnDirectManipulationDraggingStarted(nativeTarget);
    }

    _Check_return_ HRESULT GetScrollContentPresenterViewportRatios(_In_ CUIElement* nativeTarget, _In_ CDependencyObject* nativeChild, _Out_ XSIZEF* ratios)
    {
        return DirectUI::UIElement::GetScrollContentPresenterViewportRatios(nativeTarget, nativeChild, ratios);
    }

    _Check_return_ HRESULT IsScrollViewerContentScrollable(_In_ CUIElement* nativeTarget, _Out_ bool* isContentHorizontallyScrollable, _Out_ bool* isContentVerticallyScrollable)
    {
        return DirectUI::UIElement::IsScrollViewerContentScrollable(nativeTarget, isContentHorizontallyScrollable, isContentVerticallyScrollable);
    }

    _Check_return_ HRESULT GetDManipElementAndProperty(_In_ CUIElement* nativeTarget, _In_ KnownPropertyIndex targetProperty, _Outptr_ CDependencyObject** ppDManipElement, _Out_ XUINT32* pDManipProperty)
    {
        return DirectUI::UIElement::GetDManipElementAndProperty(nativeTarget, targetProperty, ppDManipElement, pDManipProperty);
    }

    _Check_return_ HRESULT GetDManipElement(_In_ CUIElement* nativeTarget, _Outptr_ CDependencyObject** ppDManipElement)
    {
        return DirectUI::UIElement::GetDManipElement(nativeTarget, ppDManipElement);
    }

    _Check_return_ HRESULT OnBringIntoViewRequested(_In_ CUIElement* pUIElement, _In_ CRoutedEventArgs* args)
    {
        return DirectUI::UIElement::OnBringIntoViewRequestedFromCore(pUIElement, args);
    }
}
