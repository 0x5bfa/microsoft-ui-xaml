// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "storyboard.h"
#include "Storyboard.g.h"

using namespace DirectUI;

_Check_return_ HRESULT StoryboardFactory::SetTargetImpl(_In_ xaml_animation::ITimeline* pTimeline, _In_ xaml::IDependencyObject* pTarget)
{
    IFCPTR_RETURN(pTimeline);
    IFCPTR_RETURN(pTarget);
    const auto timeline = static_cast<CTimeline*>(static_cast<Timeline*>(pTimeline)->GetHandle());
    const auto target = static_cast<DependencyObject*>(pTarget)->GetHandle();
    IFCPTR_RETURN(timeline);
    IFCPTR_RETURN(target);
    IFC_RETURN(timeline->SetTargetObject(target));
    return S_OK;
}

_Check_return_ HRESULT DirectUI::Storyboard::SeekImpl(_In_ wf::TimeSpan offset)
{
    HRESULT hr = S_OK;
    CValue box;

    IFC(CValueBoxer::BoxValue(&box, offset));

    IFC(static_cast<CStoryboard*>(GetHandle())->Seek(box));

Cleanup:
    RRETURN(hr);
}

_Check_return_ HRESULT DirectUI::Storyboard::GetCurrentStateImpl(_Out_ xaml_animation::ClockState* returnValue)
{
    auto currentState = checked_cast<CTimeline>(GetHandle())->GetPublicClockState();
    *returnValue = static_cast<xaml_animation::ClockState>(currentState);
    return S_OK;
}

_Check_return_ HRESULT DirectUI::Storyboard::GetCurrentTimeImpl(_Out_ wf::TimeSpan* returnValue)
{
    wf::TimeSpan currentTimeSpan = {};
    double currentTime = checked_cast<CTimeline>(GetHandle())->GetCurrentTime();

    currentTimeSpan.Duration = static_cast<INT64>(currentTime * TicksPerSecond);
    *returnValue = currentTimeSpan;

    return S_OK;
}

_Check_return_ HRESULT DirectUI::Storyboard::SeekAlignedToLastTickImpl(_In_ wf::TimeSpan offset)
{
    HRESULT hr = S_OK;
    CValue box;

    IFC(CValueBoxer::BoxValue(&box, offset));

    IFC(static_cast<CStoryboard*>(GetHandle())->SeekAlignedToLastTickPublic(box));

Cleanup:
    RRETURN(hr);
}
