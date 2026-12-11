// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WeakReferenceSource.h"
#include "JoltClasses.h"
#include <ContentControl.h>
#include <EnumDefs.g.h>
#include <weakref_ptr.h>
#include <optional>

namespace DirectUI
{
    class WindowChrome;
    class DesktopWindowImpl;
}

class CBrush;
class CUIElement;

class CWindowChrome : public CContentControl
{
    friend class DirectUI::WindowChrome;

    // this is the same for all DPIs
    static constexpr const int topBorderVisibleHeight = 1;
    static constexpr const float defaultTitlebarHeight = 32.0f;


protected:
    CWindowChrome(_In_ CCoreServices * pCore)
        : CContentControl(pCore)
    {
        SetIsCustomType();
    }

public:
    
    DECLARE_UNIFIED_CREATE();

    
    XUINT32 ParticipatesInManagedTreeInternal() override
    {
        return PARTICIPATES_IN_MANAGED_TREE;
    }
    
    _Check_return_ HRESULT Initialize(_In_ HWND parentWindow);
    
    ~CWindowChrome() override;
    
    KnownTypeIndex GetTypeIndex() const override
    {
        return DependencyObjectTraits<CWindowChrome>::Index;
    }

    DirectUI::Visibility m_titleBarVisibility = DirectUI::Visibility::Collapsed;

    _Check_return_ HRESULT OnTitleBarSizeChanged();
    _Check_return_ HRESULT SetDragRegion(RECT rf);

    bool HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, _Out_ LRESULT* pResult);

    void UpdateBridgeWindowSizePosition();
    void UpdateContainerSize(WPARAM wParam, LPARAM lParam);
    
    _Check_return_ HRESULT SetIsChromeActive(bool isActive);
    bool IsChromeActive() const  { return m_bIsActive; }

    bool IsTitlebarVisible() const;
    int GetTopBorderHeight() const noexcept;
    bool ShouldPaintTopRowOfClientArea();
    _Check_return_ HRESULT ConfigureWindowChrome();
    _Check_return_ HRESULT ApplyStyling();
    _Check_return_ HRESULT SetFocusIfNeeded();
    
    // sometimes when you need to temporarily disable dragging like in case when Content Dialog is shown
    // these apis control whether a drag region gets created or not.
    bool CanDrag() const { return m_enabledDrag; }
    void UpdateCanDragStatus(bool enabled);

private:
    enum class CaptionButtonState {Normal, Hover, Pressed};

    _Check_return_ HRESULT EnsureNonClientPointerSource(bool titleBarRequested);
    ctl::ComPtr<ixp::IAppWindow> GetAppWindow() const;

    [[nodiscard]] LRESULT OnCreate();
    
    
    // Repositions the Visual Studio in-app toolbar below the custom titlebar if necessary,
    // as the custom titlebar's glass window would otherwise intercept input to it and make it inoperable
    HRESULT RefreshToolbarOffset();
    
    _Check_return_ HRESULT UpdateDwmFrameMargins();

    bool m_bIsActive = false;
    HWND m_topLevelWindow = NULL;
    DirectUI::DesktopWindowImpl* m_desktopWindow = nullptr;
    ctl::ComPtr<ixp::IInputNonClientPointerSource> m_nonClientPointerSource;
    xref::weakref_ptr<CUIElement> m_userTitleBar;
    bool m_enabledDrag = true;
    bool m_enabledDragCached = true;
    RECT m_dragRegionCached{};
    wgr::RectInt32 m_scaledDragRegionCached{};
    bool m_isDefaultCaptionButtonStyleSet = false; // do it only the first time window chrome is created
    std::optional<int> m_appliedDwmTopFrameMargin;
    
};
