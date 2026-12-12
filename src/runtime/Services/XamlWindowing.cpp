// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlWindowing.h"
#include <JupiterControl.h>
#include <JupiterWindow.h>
#include <Window.g.h>
#include <XamlIslandRoot.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlWindowing
{
    _Check_return_ HRESULT Window_GetContentRootBounds(_In_ CDependencyObject* pObject, _Out_ XRECTF* pContentRootBounds)
    {
        return DirectUI::Window::GetContentRootBounds(pObject, pContentRootBounds);
    }

    _Check_return_ HRESULT Window_GetContentRootLayoutBounds(_In_ CDependencyObject* pObject, _Out_ XRECTF* pContentRootBounds)
    {
        return DirectUI::Window::GetContentRootLayoutBounds(pObject, pContentRootBounds);
    }

    _Check_return_ HRESULT Window_GetRootScrollViewer(_Outptr_ CDependencyObject** ppRootScrollViewer)
    {
        return DirectUI::Window::GetRootScrollViewer(ppRootScrollViewer);
    }

    bool Window_AtlasRequest(uint32_t width, uint32_t height, PixelFormat pixelFormat)
    {
        return DirectUI::Window::AtlasRequest(width, height, pixelFormat);
    }

    bool HasCompositionTargetHandlers()
    {
        return DXamlCore::CompositionTarget_HasHandlers();
    }

    void JupiterWindow_SetPointerCapture()
    {
        DXamlCore::GetCurrent()->GetControl()->GetJupiterWindow()->SetPointerCapture();
    }

    bool JupiterWindow_HasPointerCapture()
    {
        return DXamlCore::GetCurrent()->GetControl()->GetJupiterWindow()->HasPointerCapture();
    }

    void JupiterWindow_ReleasePointerCapture()
    {
        DXamlCore::GetCurrent()->GetControl()->GetJupiterWindow()->ReleasePointerCapture();
    }

    void JupiterWindow_SetFocus()
    {
        DXamlCore::GetCurrent()->GetControl()->GetJupiterWindow()->SetFocus();
    }

    _Check_return_ HRESULT OnCompositionContentStateChangedForUWP()
    {
        return DXamlCore::GetCurrent()->OnCompositionContentStateChangedForUWP();
    }

    _Check_return_ HRESULT GetVisibleContentBoundsForElement(_In_opt_ CDependencyObject* element, _Out_ wf::Rect* value)
    {
        return DXamlCore::GetCurrent()->GetVisibleContentBoundsForElement(element, value);
    }

    _Check_return_ HRESULT GetContentBoundsForElement(_In_opt_ CDependencyObject* element, _Out_ wf::Rect* value)
    {
        return DXamlCore::GetCurrent()->GetContentBoundsForElement(element, value);
    }

    _Check_return_ HRESULT GetUISettings(_Out_ ctl::ComPtr<wuv::IUISettings>& spUISettings)
    {
        return DirectUI::DXamlCore::GetCurrent()->GetUISettings(spUISettings);
    }

    void XamlIslandRoot_OnSizeChanged(_In_ CXamlIslandRoot* xamlIslandRoot)
    {
        DirectUI::XamlIslandRoot::OnSizeChangedStatic(xamlIslandRoot);
    }

    _Check_return_ HRESULT XamlIslandRoot_ReleaseContentIsland(_In_ CXamlIslandRoot* xamlIslandRoot)
    {
        return DirectUI::XamlIslandRoot::ReleaseContentIslandStatic(xamlIslandRoot);
    }

    _Check_return_ HRESULT XamlIslandRoot_RebuildContentIsland(_In_ CXamlIslandRoot* xamlIslandRoot)
    {
        return DirectUI::XamlIslandRoot::RebuildContentIslandStatic(xamlIslandRoot);
    }
}
