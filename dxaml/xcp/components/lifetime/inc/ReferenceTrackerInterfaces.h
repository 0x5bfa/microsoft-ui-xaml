// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <ReferenceTrackerExtension.h>
#include <unordered_map>
#include <unordered_set>

class CoreWindowRootScale;

#if XCP_MONITOR
#include "XcpAllocation.h"
#endif
namespace ctl
{
    class WeakReferenceSourceNoThreadId;
}

namespace DirectUI
{
    class TrackerTargetReference;
}

namespace DirectUI
{
    enum EReferenceTrackerWalkType
    {
        RTW_Unpeg,
        RTW_Find,
        RTW_Peg,
        RTW_Reachable,
        RTW_GetElementCount,
        RTW_TotalCompressedImageSize,
        RTW_None,

#if DBG
        RTW_TrackerPtrTest
#endif
    };

    //------------------------------------------------------------------------
    //
    //  Synopsis:
    //      Subset of IDxamlCore functionality for peer table management.
    //
    //------------------------------------------------------------------------

    // Runtime objects participate in the two-phase XAML shutdown. Standalone COM trackers
    // have no XAML shutdown hooks and are registered with a null value instead.
    interface ITrackedRuntimeObject
    {
        // Called under the reference tracker lock to close access to the tracked interfaces.
        virtual void DisconnectTracking() = 0;
        virtual void BeginShutdown() = 0;
        virtual _Check_return_ HRESULT EndShutdown() = 0;

    protected:
        ~ITrackedRuntimeObject() = default;
    };

    using ReferenceTrackerKey = xaml_hosting::IReferenceTrackerInternal*;
#if XCP_MONITOR
    using ReferenceTrackerTable = std::unordered_map<ReferenceTrackerKey, ITrackedRuntimeObject*,
        std::hash<ReferenceTrackerKey>, std::equal_to<ReferenceTrackerKey>,
        XcpAllocation::LeakIgnoringAllocator<std::pair<const ReferenceTrackerKey, ITrackedRuntimeObject*>>>;
#else
    using ReferenceTrackerTable = std::unordered_map<ReferenceTrackerKey, ITrackedRuntimeObject*>;
#endif

    interface IPeerTableHost
    {
        virtual const ReferenceTrackerTable& GetReferenceTrackers() const = 0;

        virtual void AddToReferenceTrackingList(_In_ xaml_hosting::IReferenceTrackerInternal* pItem) = 0;
        virtual void RemoveFromReferenceTrackingList(_In_ xaml_hosting::IReferenceTrackerInternal* pItem) = 0;
        virtual _Check_return_ HRESULT ShutdownAllPeers() = 0;

        virtual void QueueObjectForUnreachableCleanup(_In_ ctl::WeakReferenceSourceNoThreadId *pItem) = 0;
        virtual void QueueObjectForFinalRelease(_In_ ctl::WeakReferenceSourceNoThreadId *pItem) = 0;

#if DBG
        virtual void SetTrackerPtrsNeedValidation(BOOLEAN value) = 0;
        virtual BOOLEAN GetTrackerPtrsNeedValidation() = 0;
        virtual bool IsInReferenceTrackingList(_In_ xaml_hosting::IReferenceTrackerInternal* pItem) = 0;
#endif

        virtual SRWLOCK& GetReferenceSrwLock() = 0;
        virtual LONG IncrementReferenceLockEnterCount() = 0;
        virtual LONG DecrementReferenceLockEnterCount() = 0;
        virtual LONG GetReferenceLockEnterCount() = 0;
        virtual void ReferenceTrackerWalkOnCoreGCRoots(_In_ EReferenceTrackerWalkType walkType) = 0;
        virtual UINT32 GetThreadId() = 0;
    };

    //------------------------------------------------------------------------
    //
    //  Synopsis:
    //      Full interface implemented by DXamlCore.
    //
    //------------------------------------------------------------------------
    interface IDXamlCore : public IPeerTableHost
    {
        virtual bool IsInitializing() const = 0;
        virtual bool IsInitialized() = 0;
        virtual bool IsShutdown() = 0;

        virtual BOOLEAN IsFinalReleaseQueueEmpty() = 0;
        virtual UINT32 GenerateRawElementProviderRuntimeId() = 0;

        virtual std::uint64_t GetRTWElementCount() const = 0;
        virtual void SetRTWElementCount(std::uint64_t count) = 0;
        virtual std::uint64_t GetRTWTotalCompressedImageSize() const = 0;
        virtual void SetRTWTotalCompressedImageSize(std::uint64_t imageSize) = 0;
    private:
        // For use only by CoreWindowRootScale
        friend class ::CoreWindowRootScale;
    };

    //+---------------------------------------------------------------------------
    //
    //  PReferenceTrackerInternal
    //
    //  Internal pattern for processing IReferenceTracker::FindTrackerTargets, and
    //  pegging/unpegging of tracker targets.
    //
    //+---------------------------------------------------------------------------
    interface PReferenceTrackerInternal
    {
        virtual bool ReferenceTrackerWalk(_In_ EReferenceTrackerWalkType walkType, _In_ bool fIsRoot = false) = 0;
    };
}
