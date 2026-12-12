// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <atomic>
#include <wil\common.h>
#include "ComTemplates.h"

namespace ctl
{
    class ComBase;

    namespace Details
    {
        class WeakReferenceImpl final
            : public ctl::implements <IWeakReference>
        {
            friend class ctl::ComBase;

        public:

            explicit WeakReferenceImpl(_In_ ComBase *pSourceRef)
                // Set ref count to 2 to avoid unnecessary interlocked increment operation while returning
                // WeakReferenceImpl from GetWeakReference method. One reference is hold by the object the second is hold
                // by the caller of GetWeakReference method.
                : implements(2 /* initialRefCount */)
                , m_source(pSourceRef)
            {
                XCP_WEAK(&m_source);
            }

        public:
            // IWeakReference methods
            IFACEMETHODIMP Resolve(_In_ REFIID iid, _Outptr_opt_ IInspectable **objectReference) override;

            ULONG GetSourceRefCount() const noexcept
            {
                return m_state.load(std::memory_order_relaxed) & RefCountMask;
            }

            void Clear() noexcept
            {
                m_state.fetch_or(TrackerDisconnected, std::memory_order_release);
            }

        private:
            static constexpr ULONG TrackerDisconnected = 1UL << 31;
            static constexpr ULONG FinalRelease = 1UL << 30;
            static constexpr ULONG RefCountMask = FinalRelease - 1;

            ULONG TryAddStrongReference(bool allowTrackerDisconnected = false) noexcept
            {
                const auto unavailable = allowTrackerDisconnected ? FinalRelease : FinalRelease | TrackerDisconnected;
                auto state = m_state.load(std::memory_order_relaxed);
                while ((state & unavailable) == 0 && (state & RefCountMask) != 0)
                {
                    const auto count = state & RefCountMask;
                    if (count == RefCountMask)
                    {
                        IFCFAILFAST(E_UNEXPECTED);
                    }
                    if (m_state.compare_exchange_weak(state, state + 1, std::memory_order_acquire, std::memory_order_relaxed))
                    {
                        return count + 1;
                    }
                }
                return 0;
            }

            unsigned long IncrementStrongReference() noexcept
            {
                const auto count = m_state.fetch_add(1, std::memory_order_relaxed) & RefCountMask;
                if (count == RefCountMask)
                {
                    IFCFAILFAST(E_UNEXPECTED);
                }
                return count + 1;
            }

            unsigned long DecrementStrongReference() noexcept
            {
                auto state = m_state.load(std::memory_order_relaxed);
                for (;;)
                {
                    const auto count = state & RefCountMask;
                    ASSERT(count != 0);
                    // The UI-affinity queue can take an internal reference after this
                    // transition. Weak references stay closed during the queued release.
                    const auto next = count == 1 ? (state - 1) | FinalRelease : state - 1;
                    if (m_state.compare_exchange_weak(state, next, std::memory_order_acq_rel, std::memory_order_relaxed))
                    {
                        return count - 1;
                    }
                }
            }

            void Resurrect() noexcept
            {
                m_state.fetch_and(~TrackerDisconnected, std::memory_order_release);
            }

            unsigned long GetStrongReferenceCount() const noexcept { return GetSourceRefCount(); }
            void SetStrongReference(unsigned long value, bool finalRelease) noexcept
            {
                ASSERT(value <= RefCountMask);
                m_state.store(finalRelease ? value | FinalRelease : value, std::memory_order_relaxed);
            }

            std::atomic<ULONG> m_state{ 1 };
            ComBase* m_source; // Assigned at construction and used only while a strong reference is held.
        };

        // To support storing, encoding and decoding reference-count/pointers regardless of the target platform.
        // In a RuntimeClass, the refCount_ member can mean either
        //    1. actual reference count
        //    2. pointer to the weak reference object which holds the strong count
        // The member
        //    1. If it is a count, the most significant bit will be OFF
        //    2. If it is an encoded pointer to the weak reference, the most significant bit will be turned ON
        // To test which mode it is
        //    1. Test for negative
        //    2. If it is, it is an encoded pointer to the weak reference
        //    3. If it is not, it is the actual reference count
        // To yield the encoded pointer
        //    1. Test the value for negative
        //    2. If it is, shift the value to the left and cast it to a WeakReferenceImpl*
        //
        const UINT_PTR EncodeWeakReferencePointerFlag = static_cast<UINT_PTR>(1) << ((sizeof(UINT_PTR) * 8) - 1);

        union ReferenceCountOrWeakReferencePointer
        {
            // Represents the count when it is a count (in practice only the least sigficant 4 bytes)
            UINT_PTR refCount;
            // Pointer size, *signed* to help with ease of casting and such
            INT_PTR rawValue;
            // The hint that this could also be a pointer
            void* ifHighBitIsSetThenShiftLeftToYieldPointerToWeakReference;
        };

        // Helper methods to test, decode and decode the different representations of ReferenceCountOrWeakReferencePointer
        inline bool IsValueAPointerToWeakReference(INT_PTR value)
        {
            return value < 0;
        }

        inline INT_PTR EncodeWeakReferencePointer(WeakReferenceImpl* value)
        {
            ASSERT((reinterpret_cast<INT_PTR>(value) & EncodeWeakReferencePointerFlag) == 0);
            return ((reinterpret_cast<INT_PTR>(value) >> 1) | EncodeWeakReferencePointerFlag);
        }

        inline WeakReferenceImpl* DecodeWeakReferencePointer(INT_PTR value)
        {
            ASSERT(IsValueAPointerToWeakReference(value));
            return reinterpret_cast<WeakReferenceImpl*>(value << 1);
        }

        inline WeakReferenceImpl* CreateWeakReference(_In_ ComBase* sourceRef)
        {
            return new WeakReferenceImpl(sourceRef);
        }
    }
}
