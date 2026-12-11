// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "WindowChrome.g.h"
#include "Window.g.h"
#include "CWindowChrome.h"
#include "Button.g.h"
#include "DesktopWindowImpl.h"
#include "XamlRoot.g.h"
#include "DiagnosticsInterop.h"
#include "windows.graphics.h"
#include "WindowHelpers.h"
#include "Microsoft.UI.Windowing.h"


using namespace DirectUI;
namespace RectHelpers = WindowHelpers::RectHelpers;

void WindowChrome::SetDesktopWindow(_In_opt_ DesktopWindowImpl* window)
{
    if (auto chrome = static_cast<CWindowChrome*>(GetHandle()))
    {
        chrome->m_desktopWindow = window;
    }
}

_Check_return_ HRESULT WindowChromeFactory::CreateInstanceImpl(
    _In_ xaml::IWindow* parent,
    _Outptr_ xaml::IWindowChrome** ppResult)
{
    ctl::ComPtr<xaml::IWindow> parentIWindow(parent);
    ctl::ComPtr<Window> parentWindow;
    IFC_RETURN(parentIWindow.As(&parentWindow));
    HWND parentHwnd = nullptr;
    IFC_RETURN(parentWindow->get_WindowHandle(&parentHwnd));

    ctl::ComPtr<WindowChrome> windowChrome;
    IFC_RETURN(ctl::make(parentHwnd, &windowChrome));
    IFC_RETURN(windowChrome.CopyTo(ppResult));
    return S_OK;
}

_Check_return_ HRESULT WindowChrome::Initialize(_In_ HWND parentWindow)
{
    const auto chrome = static_cast<CWindowChrome*>(GetHandle());
    IFCPTR_RETURN(chrome);
    IFC_RETURN(chrome->Initialize(parentWindow));
    auto hr = m_LoadedEventHandler.AttachEventHandler(this,
        [this](auto&&... /*unused*/)
        {
            auto chrome = static_cast<CWindowChrome*>(GetHandle());
            IFC_RETURN(chrome->SetFocusIfNeeded());
            return S_OK;
        });
    IFC_RETURN(hr);
    return S_OK;
}

_Check_return_ HRESULT WindowChrome::ApplyStyling()
{
  const auto chrome = static_cast<CWindowChrome*>(GetHandle());
  IFCPTR_RETURN(chrome);
  IFC_RETURN(chrome->ApplyStyling());
  return S_OK;
}


bool WindowChrome::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, _Out_ LRESULT* pResult)
{
    auto coreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    if (coreWindowChrome)
    {
        return coreWindowChrome->HandleMessage(uMsg, wParam, lParam, pResult);
    }
    return false;    
}

void WindowChrome::ResizeContainer(WPARAM wParam, LPARAM lParam)
{
    auto coreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    if (coreWindowChrome)
    {
        coreWindowChrome->UpdateContainerSize(wParam, lParam);
    }
}

void WindowChrome::RefreshContainerSizeAndPosition()
{
    auto coreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    if (coreWindowChrome)
    {
        coreWindowChrome->UpdateBridgeWindowSizePosition();
        VERIFYHR(coreWindowChrome->OnTitleBarSizeChanged());
    }

}
_Check_return_ HRESULT WindowChrome::SetTitleBar(_In_opt_ xaml::IUIElement* titleBar)
{
    auto pCoreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    IFCPTR_RETURN(pCoreWindowChrome);
    IFC_RETURN(pCoreWindowChrome->EnsureNonClientPointerSource(titleBar != nullptr));

    //detach everything from existing titlebar
    if(m_userTitleBar.Get())
    {
        IFC_RETURN(m_titlebarSizeChangedEventHandler.DetachEventHandler(ctl::iinspectable_cast(m_userTitleBar.Get())));
        m_userTitleBar.Clear();
        pCoreWindowChrome->m_userTitleBar.reset();
    }
    
    // attach everything to new titlebar
    if (titleBar)
    {
        ctl::ComPtr<xaml::IUIElement> newTitleBarAsComPtr(titleBar);
        ctl::ComPtr<FrameworkElement> newTitleBarAsFE;
        ctl::ComPtr<UIElement> newTitleBarAsUIE;
        IFC_RETURN(newTitleBarAsComPtr.As(&newTitleBarAsUIE));
        IFC_RETURN(newTitleBarAsComPtr.As(&newTitleBarAsFE));

        SetPtrValueWithQIOrNull(m_userTitleBar, newTitleBarAsUIE.Get());
        pCoreWindowChrome->m_userTitleBar = xref::weakref_ptr<CUIElement>(newTitleBarAsUIE->GetHandle());
        auto hr = m_titlebarSizeChangedEventHandler.AttachEventHandler(newTitleBarAsFE.Get(),
            [this](IInspectable* sender, xaml::ISizeChangedEventArgs* args)
            {
                auto pCoreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
                IFCPTR_RETURN(pCoreWindowChrome);
                IFC_RETURN(pCoreWindowChrome->OnTitleBarSizeChanged());

                return S_OK;
            });
        IFC_RETURN(hr);
    }

    // Update size of the titleBar container
    IFC_RETURN(pCoreWindowChrome->OnTitleBarSizeChanged());

    return S_OK;
}


bool WindowChrome::IsChromeActive() const
{
    auto pCoreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    if (pCoreWindowChrome)
    {
        return pCoreWindowChrome->IsChromeActive();
    }
    return false;
}

_Check_return_ HRESULT WindowChrome::SetIsChromeActive(bool value)
{
    auto pCoreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    IFCPTR_RETURN(pCoreWindowChrome);
    IFC_RETURN(pCoreWindowChrome->SetIsChromeActive(value));
    return S_OK;
}


// If Window.Content is changed then one should redo window.content event listener
_Check_return_ HRESULT WindowChrome::OnContentChanged(_In_ IInspectable* oldContent,
                                                    _In_ IInspectable* newContent)
{
    IFC_RETURN(__super::OnContentChanged(oldContent, newContent));


    // Fire XamlRoot.Changed
    CXamlIslandRoot* xamlIslandRoot = VisualTree::GetXamlIslandRootForElement(GetHandle());
    xamlIslandRoot->GetContentRootNoRef()->AddPendingXamlRootChangedEvent(CContentRoot::ChangeType::Content);

    return S_OK;
}

bool WindowChrome::CanDrag() const
{
    CWindowChrome* coreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    if (coreWindowChrome)
    {
        return coreWindowChrome->CanDrag();
    }
    return false;
}

bool WindowChrome::ShouldPaintTopRowOfClientArea()
{
    const auto chrome = static_cast<CWindowChrome*>(GetHandle());
    return chrome && chrome->ShouldPaintTopRowOfClientArea();
}

void WindowChrome::UpdateCanDragStatus(bool enabled)
{
    CWindowChrome* coreWindowChrome = static_cast<CWindowChrome*>(GetHandle());
    if (coreWindowChrome)
    {
        coreWindowChrome->UpdateCanDragStatus(enabled);
    }
}
