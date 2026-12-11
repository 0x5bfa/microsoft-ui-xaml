// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "UnifiedEventArgs.h"

#include "AccessKeyHiddenEventArgs.h"
#include "AccessKeyInvokedEventArgs.h"
#include "AccessKeyShownEventArgs.h"
#include "BringIntoViewRequestedEventArgs.h"
#include "CandidateWindowBoundsChangedEventArgs.h"
#include "CharacterReceivedEventArgs.h"
#include "ComboBoxTextSubmittedEventArgs.h"
#include "ContextMenuEventArgs.h"
#include "ContextRequestedEventArgs.h"
#include "DoubleTappedEventArgs.h"
#include "DownloadProgressEventArgs.h"
#include "DragEventArgs.h"
#include "EffectiveViewportChangedEventArgs.h"
#include "ErrorEventArgs.h"
#include "EventArgs.h"
#include "ExceptionRoutedEventArgs.h"
#include "FocusManagerGotFocusEventArgs.h"
#include "FocusManagerLostFocusEventArgs.h"
#include "FocusedElementRemovedEventArgs.h"
#include "GettingFocusEventArgs.h"
#include "HasValidationErrorsChangedEventArgs.h"
#include "HoldingEventArgs.h"
#include "HyperlinkClickEventArgs.h"
#include "IsEnabledChangedEventArgs.h"
#include "IsTextTrimmedChangedEventArgs.h"
#include "KeyboardEventArgs.h"
#include "LoadedImageSourceLoadCompletedEventArgs.h"
#include "LosingFocusEventArgs.h"
#include "ManipulationCompletedEventArgs.h"
#include "ManipulationDeltaEventArgs.h"
#include "ManipulationInertiaStartingEventArgs.h"
#include "ManipulationStartedEventArgs.h"
#include "ManipulationStartingEventArgs.h"
#include "NoFocusCandidateFoundEventArgs.h"
#include "RenderedEventArgs.h"
#include "RenderingEventArgs.h"
#include "RightTappedEventArgs.h"
#include "RoutedEventArgs.h"
#include "SizeChangedEventArgs.h"
#include "SplitViewPaneClosingEventArgs.h"
#include "SvgImageSourceFailedEventArgs.h"
#include "SvgImageSourceOpenedEventArgs.h"
#include "TappedEventArgs.h"
#include "TextChangedEventArgs.h"
#include "TextCompositionEventArgs.h"
#include "TextControlCopyingToClipboardEventArgs.h"
#include "TextControlCuttingToClipboardEventArgs.h"
#include "TextControlPasteEventArgs.h"
#include "ValidationErrorEventArgs.h"
#include "VisualStateChangedEventArgs.h"
#include "application.h"
#include "pointereventargs.h"

#include "AccessKeyDisplayDismissedEventArgs.g.h"
#include "AccessKeyDisplayRequestedEventArgs.g.h"
#include "AccessKeyInvokedEventArgs.g.h"
#include "BringIntoViewRequestedEventArgs.g.h"
#include "CandidateWindowBoundsChangedEventArgs.g.h"
#include "CharacterReceivedRoutedEventArgs.g.h"
#include "ComboBoxTextSubmittedEventArgs.g.h"
#include "ContextMenuEventArgs.g.h"
#include "ContextRequestedEventArgs.g.h"
#include "DoubleTappedRoutedEventArgs.g.h"
#include "DownloadProgressEventArgs.g.h"
#include "DragEventArgs.g.h"
#include "EffectiveViewportChangedEventArgs.g.h"
#include "ExceptionRoutedEventArgs.g.h"
#include "FocusManagerGotFocusEventArgs.g.h"
#include "FocusManagerLostFocusEventArgs.g.h"
#include "FocusedElementRemovedEventArgs.g.h"
#include "GettingFocusEventArgs.g.h"
#include "HasValidationErrorsChangedEventArgs.g.h"
#include "HoldingRoutedEventArgs.g.h"
#include "HyperlinkClickEventArgs.g.h"
#include "InputValidationErrorEventArgs.g.h"
#include "IsEnabledChangedEventArgs.g.h"
#include "IsTextTrimmedChangedEventArgs.g.h"
#include "KeyRoutedEventArgs.g.h"
#include "LoadedImageSourceLoadCompletedEventArgs.g.h"
#include "LosingFocusEventArgs.g.h"
#include "ManipulationCompletedRoutedEventArgs.g.h"
#include "ManipulationDeltaRoutedEventArgs.g.h"
#include "ManipulationInertiaStartingRoutedEventArgs.g.h"
#include "ManipulationStartedRoutedEventArgs.g.h"
#include "ManipulationStartingRoutedEventArgs.g.h"
#include "NoFocusCandidateFoundEventArgs.g.h"
#include "PointerRoutedEventArgs.g.h"
#include "RenderedEventArgs.g.h"
#include "RenderingEventArgs.g.h"
#include "RightTappedRoutedEventArgs.g.h"
#include "RoutedEventArgs.g.h"
#include "SizeChangedEventArgs.g.h"
#include "SplitViewPaneClosingEventArgs.g.h"
#include "SvgImageSourceFailedEventArgs.g.h"
#include "SvgImageSourceOpenedEventArgs.g.h"
#include "TappedRoutedEventArgs.g.h"
#include "TextChangedEventArgs.g.h"
#include "TextCompositionChangedEventArgs.g.h"
#include "TextCompositionEndedEventArgs.g.h"
#include "TextCompositionStartedEventArgs.g.h"
#include "TextControlCopyingToClipboardEventArgs.g.h"
#include "TextControlCuttingToClipboardEventArgs.g.h"
#include "TextControlPasteEventArgs.g.h"
#include "VisualStateChangedEventArgs.g.h"

namespace DirectUI
{
    CEventArgs* AllocateRuntimeEventArgs(CAccessKeyDisplayDismissedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CAccessKeyDisplayDismissedEventArgs, AccessKeyDisplayDismissedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CAccessKeyDisplayRequestedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CAccessKeyDisplayRequestedEventArgs, AccessKeyDisplayRequestedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CAccessKeyInvokedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CAccessKeyInvokedEventArgs, AccessKeyInvokedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CBringIntoViewRequestedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CBringIntoViewRequestedEventArgs, BringIntoViewRequestedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CCandidateWindowBoundsChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CCandidateWindowBoundsChangedEventArgs, CandidateWindowBoundsChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CCharacterReceivedRoutedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CCharacterReceivedRoutedEventArgs, CharacterReceivedRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CComboBoxTextSubmittedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CComboBoxTextSubmittedEventArgs, ComboBoxTextSubmittedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CContextMenuEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CContextMenuEventArgs, ContextMenuEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CContextRequestedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CContextRequestedEventArgs, ContextRequestedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CDoubleTappedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CDoubleTappedEventArgs, DoubleTappedRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CDownloadProgressEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CDownloadProgressEventArgs, DownloadProgressEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CDragEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CDragEventArgs, DragEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CEffectiveViewportChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CEffectiveViewportChangedEventArgs, EffectiveViewportChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CErrorEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CErrorEventArgs, EventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CEventArgs, EventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CExceptionRoutedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CExceptionRoutedEventArgs, ExceptionRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CFocusManagerGotFocusEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CFocusManagerGotFocusEventArgs, FocusManagerGotFocusEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CFocusManagerLostFocusEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CFocusManagerLostFocusEventArgs, FocusManagerLostFocusEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CFocusedElementRemovedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CFocusedElementRemovedEventArgs, FocusedElementRemovedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CGettingFocusEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CGettingFocusEventArgs, GettingFocusEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CHasValidationErrorsChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CHasValidationErrorsChangedEventArgs, HasValidationErrorsChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CHoldingEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CHoldingEventArgs, HoldingRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CHyperlinkClickEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CHyperlinkClickEventArgs, HyperlinkClickEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CInputValidationErrorEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CInputValidationErrorEventArgs, InputValidationErrorEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CIsEnabledChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CIsEnabledChangedEventArgs, IsEnabledChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CIsTextTrimmedChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CIsTextTrimmedChangedEventArgs, IsTextTrimmedChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CKeyEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CKeyEventArgs, KeyRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CLoadedImageSourceLoadCompletedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CLoadedImageSourceLoadCompletedEventArgs, LoadedImageSourceLoadCompletedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CLosingFocusEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CLosingFocusEventArgs, LosingFocusEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CManipulationCompletedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CManipulationCompletedEventArgs, ManipulationCompletedRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CManipulationDeltaEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CManipulationDeltaEventArgs, ManipulationDeltaRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CManipulationInertiaStartingEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CManipulationInertiaStartingEventArgs, ManipulationInertiaStartingRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CManipulationStartedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CManipulationStartedEventArgs, ManipulationStartedRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CManipulationStartingEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CManipulationStartingEventArgs, ManipulationStartingRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CNoFocusCandidateFoundEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CNoFocusCandidateFoundEventArgs, NoFocusCandidateFoundEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CPointerEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CPointerEventArgs, PointerRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CRenderedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CRenderedEventArgs, RenderedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CRenderingEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CRenderingEventArgs, RenderingEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CRightTappedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CRightTappedEventArgs, RightTappedRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CRoutedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CRoutedEventArgs, RoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CSizeChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CSizeChangedEventArgs, SizeChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CSplitViewPaneClosingEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CSplitViewPaneClosingEventArgs, SplitViewPaneClosingEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CStartupEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CStartupEventArgs, EventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CSvgImageSourceFailedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CSvgImageSourceFailedEventArgs, SvgImageSourceFailedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CSvgImageSourceOpenedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CSvgImageSourceOpenedEventArgs, SvgImageSourceOpenedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTappedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTappedEventArgs, TappedRoutedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTextChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTextChangedEventArgs, TextChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTextCompositionChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTextCompositionChangedEventArgs, TextCompositionChangedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTextCompositionEndedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTextCompositionEndedEventArgs, TextCompositionEndedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTextCompositionStartedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTextCompositionStartedEventArgs, TextCompositionStartedEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTextControlCopyingToClipboardEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTextControlCopyingToClipboardEventArgs, TextControlCopyingToClipboardEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTextControlCuttingToClipboardEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTextControlCuttingToClipboardEventArgs, TextControlCuttingToClipboardEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CTextControlPasteEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CTextControlPasteEventArgs, TextControlPasteEventArgs>::Allocate(construct, arguments);
    }

    CEventArgs* AllocateRuntimeEventArgs(CVisualStateChangedEventArgs*, ConstructEventArgs construct, void* arguments)
    {
        return UnifiedEventArgs<CVisualStateChangedEventArgs, VisualStateChangedEventArgs>::Allocate(construct, arguments);
    }
}
