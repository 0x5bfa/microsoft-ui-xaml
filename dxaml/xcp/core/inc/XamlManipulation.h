// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minwindef.h>
#include <minxcptypes.h>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CRoutedEventArgs;
class CUIElement;
enum class KnownPropertyIndex : UINT16;

namespace XamlManipulation
{
    _Check_return_ HRESULT OnDirectManipulationDraggingStarted(_In_ CUIElement* nativeTarget);

    _Check_return_ HRESULT GetScrollContentPresenterViewportRatios(_In_ CUIElement* nativeTarget, _In_ CDependencyObject* nativeChild, _Out_ XSIZEF* ratios);

    _Check_return_ HRESULT IsScrollViewerContentScrollable(_In_ CUIElement* nativeTarget, _Out_ bool* isContentHorizontallyScrollable, _Out_ bool* isContentVerticallyScrollable);

    _Check_return_ HRESULT GetDManipElementAndProperty(_In_ CUIElement* nativeTarget, _In_ KnownPropertyIndex targetProperty, _Outptr_ CDependencyObject** ppDManipElement, _Out_ XUINT32* pDManipProperty);

    _Check_return_ HRESULT GetDManipElement(_In_ CUIElement* nativeTarget, _Outptr_ CDependencyObject** ppDManipElement);

    _Check_return_ HRESULT OnBringIntoViewRequested(_In_ CUIElement* pUIElement, _In_ CRoutedEventArgs* args);
}
