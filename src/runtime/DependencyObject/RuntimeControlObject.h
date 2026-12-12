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
    // Controls that always participate in reference tracking publish their WinRT
    // identity once. Their native state and interfaces live in the complete object
    // until both native and COM final-release work has finished.
    template <typename TNative, typename TFramework>
    class RuntimeControlObject final : public TNative, public ctl::ComObject<TFramework>
    {
        using Projection = ctl::ComObject<TFramework>;

    public:
        template <typename... Args>
        static _Check_return_ HRESULT Create(
            _Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters, Args&&... args)
        {
            *object = nullptr;
            if (parameters->m_value.GetType() == valueString)
            {
                IFC_RETURN(E_NOTIMPL);
            }

            auto* instance = new RuntimeControlObject(parameters->m_outer, parameters->m_pCore, std::forward<Args>(args)...);
            const auto hr = CDependencyObject::ValidateAndInit(instance, object);
            if (FAILED(hr))
            {
                delete instance;
                IFC_RETURN(hr);
            }
            return S_OK;
        }

    private:
        enum class Phase : uint8_t
        {
            Unpublished,
            Initializing,
            Connected,
            Disconnecting,
            Closed,
        };

        static constexpr uint8_t NativeReleased = 0x80;

        template <typename... Args>
        explicit RuntimeControlObject(_In_opt_ IInspectable* outer, Args&&... args)
            : TNative(std::forward<Args>(args)...)
            , Projection(outer)
        {
            ASSERT(TNative::ParticipatesInManagedTreeInternal() == PARTICIPATES_IN_MANAGED_TREE);
        }

        ~RuntimeControlObject() override = default;

        CDependencyObject* GetUnifiedCoreObject() const override
        {
            return const_cast<RuntimeControlObject*>(this);
        }

        DependencyObject* AcquireUnifiedFrameworkObject(_In_opt_ IInspectable* outer) override
        {
            auto state = static_cast<uint8_t>(Phase::Unpublished);
            if (outer != this->m_pControllingUnknown ||
                !m_lifetime.compare_exchange_strong(state, static_cast<uint8_t>(Phase::Initializing)))
            {
                return nullptr;
            }

            return static_cast<Projection*>(this);
        }

        DependencyObject* GetRuntimeInterfaceNoRef() const override
        {
            return GetPhase(m_lifetime.load(std::memory_order_acquire)) == Phase::Connected
                ? static_cast<Projection*>(const_cast<RuntimeControlObject*>(this))
                : nullptr;
        }

        bool IsUnifiedFrameworkObjectDisconnected() const override
        {
            const auto phase = GetPhase(m_lifetime.load(std::memory_order_acquire));
            return phase == Phase::Disconnecting || phase == Phase::Closed;
        }

        void SetUnifiedFrameworkObjectConnected(bool connected) override
        {
            ASSERT(GetPhase(m_lifetime.load(std::memory_order_relaxed)) == Phase::Initializing || !connected);
            SetPhase(connected ? Phase::Connected : Phase::Disconnecting);
        }

        void DestroyOnFinalNativeRelease() override
        {
            const auto state = m_lifetime.fetch_or(NativeReleased, std::memory_order_acq_rel);
            const auto phase = GetPhase(state);
            if (phase == Phase::Unpublished || phase == Phase::Closed)
            {
                delete this;
            }
        }

        void DestroyOnFinalRelease() override
        {
            // The COM final-release callback has finished using the object. The
            // native side may have dropped its last reference during that callback.
            if (SetPhase(Phase::Closed) & NativeReleased)
            {
                delete this;
            }
        }

        static Phase GetPhase(uint8_t state) noexcept
        {
            return static_cast<Phase>(state & ~NativeReleased);
        }

        uint8_t SetPhase(Phase phase) noexcept
        {
            auto state = m_lifetime.load(std::memory_order_relaxed);
            while (!m_lifetime.compare_exchange_weak(
                state, static_cast<uint8_t>((state & NativeReleased) | static_cast<uint8_t>(phase)),
                std::memory_order_acq_rel, std::memory_order_relaxed))
            {
            }
            return state;
        }

        std::atomic<uint8_t> m_lifetime{ static_cast<uint8_t>(Phase::Unpublished) };
    };
}
