// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlTransitions.h"
#include <Transition.g.h>
#include <Timeline.g.h>
#include <StaggerFunctionBase.g.h>
#include <UIElement.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlTransitions
{
    bool ShouldPlayImplicitShowHideAnimation(_In_ CUIElement* nativeTarget)
    {
        return DirectUI::UIElement::ShouldPlayImplicitShowHideAnimation(nativeTarget);
    }

    _Check_return_ HRESULT ParticipateInTransition(_In_ CDependencyObject* nativeTransition, _In_ CDependencyObject* nativeUIElement, _In_ XINT32 transitionTrigger, _Out_ bool* DoesParticipate)
    {
        return DirectUI::Transition::ParticipateInTransition(nativeTransition, nativeUIElement, transitionTrigger, DoesParticipate);
    }

    _Check_return_ HRESULT CreateStoryboardsForTransition(_In_ CDependencyObject* nativeTransition, _In_ CDependencyObject* nativeUIElement, _In_ XRECTF startBounds, _In_ XRECTF destinationBounds, _In_ XINT32 transitionTrigger, _Out_ XINT32* cStoryboards, _Outptr_result_buffer_(* cStoryboards) CStoryboard*** pppTransitionStoryboard, _Out_ DirectUI::TransitionParent* parentToTransitionEnum)
    {
        return DirectUI::Transition::CreateStoryboardsForTransition(nativeTransition, nativeUIElement, startBounds, destinationBounds, transitionTrigger, cStoryboards, pppTransitionStoryboard, parentToTransitionEnum);
    }

    _Check_return_ HRESULT NotifyLayoutTransitionStart(_In_ CDependencyObject* nativeUIElement)
    {
        return DirectUI::Transition::NotifyLayoutTransitionStart(nativeUIElement);
    }

    _Check_return_ HRESULT NotifyLayoutTransitionEnd(_In_ CDependencyObject* nativeUIElement)
    {
        return DirectUI::Transition::NotifyLayoutTransitionEnd(nativeUIElement);
    }

    _Check_return_ HRESULT StaggerManaged(_In_ CDependencyObject* nativeStaggerFunction, _In_ XINT32 cElements, _In_reads_(cElements) CUIElement** ppElements, _In_reads_(cElements) XRECTF* pBounds, _Out_writes_(cElements) XFLOAT* pDelays)
    {
        return DirectUI::StaggerFunctionBase::GetTransitionDelayValues(nativeStaggerFunction, cElements, ppElements, pBounds, pDelays);
    }

    _Check_return_ HRESULT GetDynamicTimelines(_In_ CDependencyObject* pNativeDynamicTimeline, _In_ bool bGenerateSteadyStateOnly, _In_ CValue* pNativeTimelineCollection)
    {
        HRESULT hr = S_OK;

        DependencyObject* pPeer = NULL;
        Timeline* pThemeAnimation = NULL;     // currently only ThemeAnimation is supported
        wfc::IVector<xaml_animation::Timeline*>* pTimelines = NULL;

        // peer
        IFC(DirectUI::DependencyObject::GetRuntimeInterface(pNativeDynamicTimeline, &pPeer));
        pThemeAnimation = static_cast<Timeline*>(pPeer);

        // children collection
        IFC(CValueBoxer::UnboxObjectValue(pNativeTimelineCollection, MetadataAPI::GetClassInfoByIndex(KnownTypeIndex::TimelineCollection), __uuidof(wfc::IVector<xaml_animation::Timeline*>), reinterpret_cast<void**>(&pTimelines)));

        // execute
        IFC(pThemeAnimation->CreateTimelines(!!bGenerateSteadyStateOnly, pTimelines));

        Cleanup:
        ctl::release_interface(pThemeAnimation);
        ReleaseInterface(pTimelines);
        RRETURN(hr);
    }
}
