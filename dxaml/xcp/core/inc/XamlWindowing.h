// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <NamespaceAliases.h>
#include <PixelFormat.h>
#include <cstdint>
#include <fwd/windows.foundation.h>
#include <fwd/windows.ui.viewmanagement.h>
#include <minxcptypes.h>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CXamlIslandRoot;
namespace ctl { template<class T> class ComPtr; }

namespace XamlWindowing
{
    _Check_return_ HRESULT Window_GetContentRootBounds(_In_ CDependencyObject* pObject, _Out_ XRECTF* pContentRootBounds);

    _Check_return_ HRESULT Window_GetContentRootLayoutBounds(_In_ CDependencyObject* pObject, _Out_ XRECTF* pContentRootBounds);

    _Check_return_ HRESULT Window_GetRootScrollViewer(_Outptr_ CDependencyObject** ppRootScrollViewer);

    bool Window_AtlasRequest(uint32_t width, uint32_t height, PixelFormat pixelFormat);

    bool HasCompositionTargetHandlers();

    void JupiterWindow_SetPointerCapture();

    bool JupiterWindow_HasPointerCapture();

    void JupiterWindow_ReleasePointerCapture();

    void JupiterWindow_SetFocus();

    _Check_return_ HRESULT OnCompositionContentStateChangedForUWP();

    _Check_return_ HRESULT GetVisibleContentBoundsForElement(_In_opt_ CDependencyObject* element, _Out_ wf::Rect* value);

    _Check_return_ HRESULT GetContentBoundsForElement(_In_opt_ CDependencyObject* element, _Out_ wf::Rect* value);

    _Check_return_ HRESULT GetUISettings(_Out_ ctl::ComPtr<wuv::IUISettings>& spUISettings);

    void XamlIslandRoot_OnSizeChanged(_In_ CXamlIslandRoot* xamlIslandRoot);

    _Check_return_ HRESULT XamlIslandRoot_ReleaseContentIsland(_In_ CXamlIslandRoot* xamlIslandRoot);

    _Check_return_ HRESULT XamlIslandRoot_RebuildContentIsland(_In_ CXamlIslandRoot* xamlIslandRoot);
}
