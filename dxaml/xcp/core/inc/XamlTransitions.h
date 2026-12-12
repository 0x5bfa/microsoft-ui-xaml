// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <cstdint>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CStoryboard;
class CUIElement;
class CValue;
namespace DirectUI { enum class TransitionParent : uint8_t; }

namespace XamlTransitions
{
    bool ShouldPlayImplicitShowHideAnimation(_In_ CUIElement* nativeTarget);

    _Check_return_ HRESULT ParticipateInTransition(_In_ CDependencyObject* nativeTransition, _In_ CDependencyObject* nativeUIElement, _In_ XINT32 transitionTrigger, _Out_ bool* DoesParticipate);

    _Check_return_ HRESULT CreateStoryboardsForTransition(_In_ CDependencyObject* nativeTransition, _In_ CDependencyObject* nativeUIElement, _In_ XRECTF startBounds, _In_ XRECTF destinationBounds, _In_ XINT32 transitionTrigger, _Out_ XINT32* cStoryboards, _Outptr_result_buffer_(* cStoryboards) CStoryboard*** pppTransitionStoryboard, _Out_ DirectUI::TransitionParent* parentToTransitionEnum);

    _Check_return_ HRESULT NotifyLayoutTransitionStart(_In_ CDependencyObject* nativeUIElement);

    _Check_return_ HRESULT NotifyLayoutTransitionEnd(_In_ CDependencyObject* nativeUIElement);

    _Check_return_ HRESULT StaggerManaged(_In_ CDependencyObject* nativeStaggerFunction, _In_ XINT32 cElements, _In_reads_(cElements) CUIElement** ppElements, _In_reads_(cElements) XRECTF* pBounds, _Out_writes_(cElements) XFLOAT* pDelays);

    _Check_return_ HRESULT GetDynamicTimelines(_In_ CDependencyObject* nativeDynamicTimeline, _In_ bool bGenerateSteadyStateOnly, _In_ CValue* timelineCollection);
}
