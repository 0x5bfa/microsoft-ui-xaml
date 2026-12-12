// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CContentControl;
class CCoreServices;
class CGeneralTransform;
class CUIElement;
class CValue;
enum class KnownPropertyIndex : uint16_t;

namespace XamlVisualTree
{
    // Keep these in sync with VisualTreeHelper::RelativeKind
    const XINT32 VisualRelativeKind_Child = 0;
    const XINT32 VisualRelativeKind_Parent = 1;
    const XINT32 VisualRelativeKind_Root = 2;

    _Check_return_ HRESULT GetVisualRelative(
        _In_ CUIElement* pElement,
        _In_ XINT32 iRelativeLinkKind,
        _Inout_ CValue* pRelative);

    _Check_return_ HRESULT ClearChildren(
        _In_ CUIElement* pElement);

    _Check_return_ HRESULT TryGetContentTemplateRoot(
        _In_ CContentControl* pContentControl,
        _Outptr_ CUIElement** ppContentTemplateRoot);

    _Check_return_ HRESULT ValidateSwapChainPageProperty(
        _In_ CCoreServices* pCore,
        _In_ CUIElement *pUIElement,
        KnownPropertyIndex propertyIndex);

    _Check_return_ HRESULT ValidateSwapChainPageRoot(
        _In_ CCoreServices* pCore,
        _In_ CUIElement *pUIElement);

    _Check_return_ HRESULT ValidateSwapChainPageProperties(
        _In_ CCoreServices* pCore,
        _In_ CUIElement *pUIElement);

    _Check_return_ HRESULT TransformRootToVisual(
        _In_ CCoreServices* pCore,
        _In_opt_ CUIElement* pRelativeElement,
        _Outptr_ CGeneralTransform** returnValue);
}
