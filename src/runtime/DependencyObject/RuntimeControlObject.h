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
    // Publication belongs to the complete control object. The native reference
    // count and the inner COM count continue to serve their respective callers.
    class RuntimeControlLifetime
    {
        friend class DependencyObject;
        template <typename, typename> friend class RuntimeControlObject;

    public:
        DependencyObject& Object() const noexcept { return m_object; }

        DependencyObject* GetPublishedObject() const noexcept
        {
            return GetPhase(m_state.load(std::memory_order_acquire)) == Phase::Published ? &m_object : nullptr;
        }

        bool IsClosing() const noexcept
        {
            const auto phase = GetPhase(m_state.load(std::memory_order_acquire));
            return phase == Phase::Closing || phase == Phase::Closed;
        }

    private:
        enum class Phase : uint8_t { Unpublished, Publishing, Published, Closing, Closed };
        static constexpr uint8_t NativeReleased = 0x80;
        static constexpr uint8_t ReleasingResources = 0x40;
        static constexpr uint8_t Flags = NativeReleased | ReleasingResources;

        explicit RuntimeControlLifetime(DependencyObject& object) noexcept : m_object(object) {}

        bool BeginPublication(_In_opt_ IInspectable* outer) noexcept
        {
            const auto identity = static_cast<ctl::ComObjectBase*>(m_object.AsNonDelegatingInspectable());
            auto expected = static_cast<uint8_t>(Phase::Unpublished);
            return outer == (identity ? identity->GetControllingUnknown() : nullptr) &&
                m_state.compare_exchange_strong(expected, static_cast<uint8_t>(Phase::Publishing));
        }

        bool CompletePublication() noexcept
        {
            auto expected = static_cast<uint8_t>(Phase::Publishing);
            return m_state.compare_exchange_strong(expected, static_cast<uint8_t>(Phase::Published));
        }

        void StopPublication() noexcept
        {
            auto state = m_state.load(std::memory_order_acquire);
            while (GetPhase(state) == Phase::Publishing || GetPhase(state) == Phase::Published)
            {
                if (m_state.compare_exchange_weak(state, WithPhase(state, Phase::Closing)))
                {
                    return;
                }
            }
        }

        bool BeginResourceRelease() noexcept
        {
            StopPublication();
            return (m_state.fetch_or(ReleasingResources, std::memory_order_acq_rel) & ReleasingResources) == 0;
        }

        bool ReleaseNative() noexcept
        {
            const auto phase = GetPhase(m_state.fetch_or(NativeReleased, std::memory_order_acq_rel));
            return phase == Phase::Unpublished || phase == Phase::Closed;
        }

        bool FinishComRelease() noexcept
        {
            auto state = m_state.load(std::memory_order_relaxed);
            while (!m_state.compare_exchange_weak(state, WithPhase(state, Phase::Closed)))
            {
            }
            return (state & NativeReleased) != 0;
        }

        static Phase GetPhase(uint8_t state) noexcept
        {
            return static_cast<Phase>(state & ~Flags);
        }

        static uint8_t WithPhase(uint8_t state, Phase phase) noexcept
        {
            return static_cast<uint8_t>((state & Flags) | static_cast<uint8_t>(phase));
        }

        DependencyObject& m_object;
        std::atomic<uint8_t> m_state{ static_cast<uint8_t>(Phase::Unpublished) };
    };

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
        template <typename... Args>
        explicit RuntimeControlObject(_In_opt_ IInspectable* outer, Args&&... args)
            : TNative(std::forward<Args>(args)...)
            , Projection(outer)
            , m_lifetime(static_cast<Projection&>(*this))
        {
            ASSERT(TNative::ParticipatesInManagedTreeInternal() == PARTICIPATES_IN_MANAGED_TREE);
        }

        ~RuntimeControlObject() override = default;

        CDependencyObject* GetUnifiedCoreObject() const override
        {
            return const_cast<RuntimeControlObject*>(this);
        }

        RuntimeControlLifetime* GetRuntimeControlLifetime() const noexcept override
        {
            return &m_lifetime;
        }

        void DestroyOnFinalNativeRelease() override
        {
            if (m_lifetime.ReleaseNative())
            {
                delete this;
            }
        }

        void DestroyOnFinalRelease() override
        {
            // The COM final-release callback has finished using the object. The
            // native side may have dropped its last reference during that callback.
            if (m_lifetime.FinishComRelease())
            {
                delete this;
            }
        }

        mutable RuntimeControlLifetime m_lifetime;
    };
}
