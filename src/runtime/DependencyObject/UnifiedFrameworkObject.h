// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CDependencyObject.h"
#include "ComObject.h"
#include "CreateParameters.h"
#include "DependencyObject.h"

#include <atomic>

namespace DirectUI
{
    template <typename TNative, typename TFramework, bool ConstructFrameworkEagerly = true>
    class UnifiedFrameworkObject final : public TNative
    {
        class Framework : public TFramework
        {
        public:
            explicit Framework(UnifiedFrameworkObject& owner) : m_owner(owner) {}

        private:
            CDependencyObject* GetUnifiedCoreObject() const override { return &m_owner; }
            void DestroyOnFinalRelease() override { m_owner.DestroyFramework(); }

            UnifiedFrameworkObject& m_owner;
        };

        using Projection = ctl::ComObject<Framework>;

    public:
        template <typename... Args>
        static _Check_return_ HRESULT Create(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters, Args&&... args)
        {
            if (parameters->m_value.GetType() == valueString)
            {
                IFC_RETURN(E_NOTIMPL);
            }

            IFC_RETURN(CreateWithNativeArgs(object, parameters->m_outer, parameters->m_pCore, std::forward<Args>(args)...));
            return S_OK;
        }

        static _Check_return_ HRESULT CreateAutomationPeer(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters)
        {
            if (parameters->m_value.GetType() != valueObject)
            {
                IFC_RETURN(E_NOTIMPL);
            }

            IFC_RETURN(CreateWithNativeArgs(object, parameters->m_outer, parameters->m_pCore, parameters->m_value));
            return S_OK;
        }

        template <typename... Args>
        static UnifiedFrameworkObject* Allocate(_In_opt_ IInspectable* outer, Args&&... args)
        {
            return new UnifiedFrameworkObject(outer, std::forward<Args>(args)...);
        }

    private:
        template <typename... Args>
        explicit UnifiedFrameworkObject(_In_opt_ IInspectable* outer, Args&&... args)
            : TNative(std::forward<Args>(args)...)
            , m_outer(outer)
        {
            if constexpr (ConstructFrameworkEagerly)
            {
                Projection::ConstructInPlace(&m_projection, m_outer, *this);
            }
        }

        // The active union member is explicitly destroyed according to its publication state.
#pragma warning(suppress: 4583)
        ~UnifiedFrameworkObject() override
        {
            auto state = m_frameworkState.load(std::memory_order_relaxed);
            if (state == FrameworkState::Available || state == FrameworkState::Closed)
            {
                m_projection.~Projection();
            }
        }

        template <typename... Args>
        static _Check_return_ HRESULT CreateWithNativeArgs(
            _Outptr_ CDependencyObject** object, _In_opt_ IInspectable* outer, Args&&... args)
        {
            auto instance = Allocate(outer, std::forward<Args>(args)...);
            const auto hr = CDependencyObject::ValidateAndInit(instance, object);
            if (FAILED(hr))
            {
                delete instance;
                IFC_RETURN(hr);
            }
            return S_OK;
        }

        enum class FrameworkState
        {
            Available,
            Initializing,
            Connected,
            Disconnecting,
            Vacant,
            Closed,
        };

        DependencyObject* AcquireUnifiedFrameworkObject(_In_opt_ IInspectable* outer) override
        {
            auto previous = m_frameworkState.load(std::memory_order_acquire);
            if (outer != m_outer ||
                (previous != FrameworkState::Available && previous != FrameworkState::Vacant) ||
                !m_frameworkState.compare_exchange_strong(previous, FrameworkState::Initializing))
            {
                return nullptr;
            }

            // The caller holds a native reference while taking ownership of the
            // WinRT subobject's initial COM reference.
            m_liveParts.fetch_add(1, std::memory_order_relaxed);
            if (previous == FrameworkState::Vacant)
            {
                // Each activation constructs its own weak reference source in
                // the storage the native object already owns.
                return Projection::ConstructInPlace(&m_projection, m_outer, *this);
            }
            return &m_projection;
        }

        DependencyObject* GetLegacyRuntimeInterfaceNoRef() const override
        {
            return m_frameworkState.load(std::memory_order_acquire) == FrameworkState::Connected
                ? const_cast<Projection*>(&m_projection)
                : nullptr;
        }

        bool IsUnifiedFrameworkObjectDisconnected() const override
        {
            auto state = m_frameworkState.load(std::memory_order_acquire);
            return state == FrameworkState::Disconnecting || state == FrameworkState::Closed;
        }

        void SetUnifiedFrameworkObjectConnected(bool connected) override
        {
            ASSERT(!connected || m_frameworkState.load(std::memory_order_relaxed) == FrameworkState::Initializing);
            m_frameworkState.store(connected ? FrameworkState::Connected : FrameworkState::Disconnecting, std::memory_order_release);
        }

        void DestroyOnFinalNativeRelease() override
        {
            ReleasePart();
        }

        void DestroyFramework()
        {
            SetUnifiedFrameworkObjectConnected(false);

            // Preserve the existing rule for stateless objects. An aggregated
            // instance can never be reopened with its former controlling unknown.
            const bool canReuse = !m_outer && this->CanRecreateFrameworkObject();
            if (canReuse)
            {
                m_projection.~Projection();
            }
            m_frameworkState.store(canReuse ? FrameworkState::Vacant : FrameworkState::Closed, std::memory_order_release);
            ReleasePart();
        }

        void ReleasePart()
        {
            // The complete object stays alive until the native references and
            // any active WinRT projection have finished their release callbacks.
            if (m_liveParts.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }

        std::atomic<FrameworkState> m_frameworkState{
            ConstructFrameworkEagerly ? FrameworkState::Available : FrameworkState::Vacant };
        std::atomic<unsigned int> m_liveParts{ 1 };
        IInspectable* const m_outer;
        union { Projection m_projection; };
    };
}
