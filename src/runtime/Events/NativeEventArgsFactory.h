// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EventArgs.h"
#include <new>
#include <utility>
#include <xref_ptr.h>

class CAccessKeyDisplayDismissedEventArgs;
class CAccessKeyDisplayRequestedEventArgs;
class CAccessKeyInvokedEventArgs;
class CBringIntoViewRequestedEventArgs;
class CCandidateWindowBoundsChangedEventArgs;
class CCharacterReceivedRoutedEventArgs;
class CComboBoxTextSubmittedEventArgs;
class CContextMenuEventArgs;
class CContextRequestedEventArgs;
class CDoubleTappedEventArgs;
class CDownloadProgressEventArgs;
class CDragEventArgs;
class CEffectiveViewportChangedEventArgs;
class CErrorEventArgs;
class CExceptionRoutedEventArgs;
class CFocusManagerGotFocusEventArgs;
class CFocusManagerLostFocusEventArgs;
class CFocusedElementRemovedEventArgs;
class CGettingFocusEventArgs;
class CHasValidationErrorsChangedEventArgs;
class CHoldingEventArgs;
class CHyperlinkClickEventArgs;
class CInputValidationErrorEventArgs;
class CIsEnabledChangedEventArgs;
class CIsTextTrimmedChangedEventArgs;
class CKeyEventArgs;
class CLoadedImageSourceLoadCompletedEventArgs;
class CLosingFocusEventArgs;
class CManipulationCompletedEventArgs;
class CManipulationDeltaEventArgs;
class CManipulationInertiaStartingEventArgs;
class CManipulationStartedEventArgs;
class CManipulationStartingEventArgs;
class CNoFocusCandidateFoundEventArgs;
class CPointerEventArgs;
class CRenderedEventArgs;
class CRenderingEventArgs;
class CRightTappedEventArgs;
class CRoutedEventArgs;
class CSizeChangedEventArgs;
class CSplitViewPaneClosingEventArgs;
class CStartupEventArgs;
class CSvgImageSourceFailedEventArgs;
class CSvgImageSourceOpenedEventArgs;
class CTappedEventArgs;
class CTextChangedEventArgs;
class CTextCompositionChangedEventArgs;
class CTextCompositionEndedEventArgs;
class CTextCompositionStartedEventArgs;
class CTextControlCopyingToClipboardEventArgs;
class CTextControlCuttingToClipboardEventArgs;
class CTextControlPasteEventArgs;
class CVisualStateChangedEventArgs;

namespace DirectUI
{
    using ConstructEventArgs = CEventArgs* (*)(void* storage, void* arguments);

    CEventArgs* AllocateRuntimeEventArgs(CAccessKeyDisplayDismissedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CAccessKeyDisplayRequestedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CAccessKeyInvokedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CBringIntoViewRequestedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CCandidateWindowBoundsChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CCharacterReceivedRoutedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CComboBoxTextSubmittedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CContextMenuEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CContextRequestedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CDoubleTappedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CDownloadProgressEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CDragEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CEffectiveViewportChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CErrorEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CExceptionRoutedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CFocusManagerGotFocusEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CFocusManagerLostFocusEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CFocusedElementRemovedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CGettingFocusEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CHasValidationErrorsChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CHoldingEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CHyperlinkClickEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CInputValidationErrorEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CIsEnabledChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CIsTextTrimmedChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CKeyEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CLoadedImageSourceLoadCompletedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CLosingFocusEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CManipulationCompletedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CManipulationDeltaEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CManipulationInertiaStartingEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CManipulationStartedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CManipulationStartingEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CNoFocusCandidateFoundEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CPointerEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CRenderedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CRenderingEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CRightTappedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CRoutedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CSizeChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CSplitViewPaneClosingEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CStartupEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CSvgImageSourceFailedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CSvgImageSourceOpenedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTappedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTextChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTextCompositionChangedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTextCompositionEndedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTextCompositionStartedEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTextControlCopyingToClipboardEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTextControlCuttingToClipboardEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CTextControlPasteEventArgs*, ConstructEventArgs construct, void* arguments);
    CEventArgs* AllocateRuntimeEventArgs(CVisualStateChangedEventArgs*, ConstructEventArgs construct, void* arguments);

    template <typename TNative>
    CEventArgs* AllocateRuntimeEventArgs(TNative*, ConstructEventArgs, void*) = delete;

    template <typename TNative, typename TConstruct>
    TNative* MakeRuntimeEventArgsWith(TConstruct construct)
    {
        return static_cast<TNative*>(AllocateRuntimeEventArgs(
            static_cast<TNative*>(nullptr),
            [](void* storage, void* arguments) -> CEventArgs*
            {
                return (*static_cast<TConstruct*>(arguments))(storage);
            }, &construct));
    }

    template <typename TNative, typename... Args>
    TNative* MakeRuntimeEventArgs(Args&&... args)
    {
        return MakeRuntimeEventArgsWith<TNative>([&](void* storage)
        {
            return ::new (storage) TNative(std::forward<Args>(args)...);
        });
    }

    template <typename TNative, typename... Args>
    xref_ptr<TNative> MakeRuntimeEventArgsRef(Args&&... args)
    {
        xref_ptr<TNative> result;
        result.attach(MakeRuntimeEventArgs<TNative>(std::forward<Args>(args)...));
        return result;
    }
}
