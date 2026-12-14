// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ComObject.h"
#include "FrameworkEventArgs.h"
#include "NativeEventArgsFactory.h"

#include <atomic>
#include <wil/resource.h>

namespace DirectUI
{
    template <typename TNative, typename TFramework>
    class UnifiedEventArgs final : public EventArgsAllocation
    {
        class Framework : public TFramework
        {
        public:
            explicit Framework(UnifiedEventArgs& owner) : m_owner(owner) {}

            ctl::ComPtr<IWeakReference> GetProjectionWeakReference()
            {
                return this->GetWeakReferenceImpl();
            }

        private:
            void DestroyOnFinalRelease() override { m_owner.DestroyProjection(); }

            UnifiedEventArgs& m_owner;
        };

        using Projection = ctl::ComObject<Framework>;

    public:
        static CEventArgs* Allocate(ConstructEventArgs construct, void* arguments)
        {
            auto* owner = new UnifiedEventArgs(construct, arguments, nullptr);
            return &owner->m_native;
        }

        template <typename... Args>
        static _Check_return_ HRESULT Activate(
            _In_opt_ IInspectable* outer, _Outptr_ IInspectable** result, Args&&... args)
        {
            *result = nullptr;
            auto arguments = std::forward_as_tuple(std::forward<Args>(args)...);
            using Arguments = decltype(arguments);
            auto construct = [](void* storage, void* context) -> CEventArgs*
            {
                return std::apply([storage](auto&&... values) -> CEventArgs*
                {
                    return ::new (storage) TNative(std::forward<decltype(values)>(values)...);
                }, std::move(*static_cast<Arguments*>(context)));
            };
            auto* owner = new UnifiedEventArgs(construct, &arguments, outer);
            xref_ptr<CEventArgs> native;
            native.attach(&owner->m_native);

            return owner->CreateProjection(result);
        }

    private:
        enum class ProjectionState { Vacant, Initializing, Active, Disconnecting, Closed };

        UnifiedEventArgs(ConstructEventArgs construct, void* arguments, _In_opt_ IInspectable* outer)
            : m_outer(outer)
        {
            construct(&m_native, arguments)->m_allocation = this;
        }

#pragma warning(suppress: 4583) // Both subobjects are released before their storage.
        ~UnifiedEventArgs() {}

        _Check_return_ HRESULT QueryInterface(REFIID iid, _Outptr_ void** result) override
        {
            ctl::ComPtr<IInspectable> instance;
            IFC_RETURN(GetProjection(&instance));
            IFC_RETURN(instance.CopyTo(iid, result));
            return S_OK;
        }

        _Check_return_ HRESULT GetProjection(_Outptr_ IInspectable** result)
        {
            *result = nullptr;
            ctl::ComPtr<IWeakReference> weak;
            {
                auto lock = wil::AcquireSRWLockExclusive(&m_lock);
                weak = m_weakProjection;
            }

            if (weak)
            {
                IFC_RETURN(weak->Resolve(__uuidof(IInspectable), result));
                if (*result)
                {
                    return S_OK;
                }
            }
            return CreateProjection(result);
        }

        _Check_return_ HRESULT CreateProjection(_Outptr_ IInspectable** result)
        {
            {
                auto lock = wil::AcquireSRWLockExclusive(&m_lock);
                if (m_state != ProjectionState::Vacant)
                {
                    IFC_RETURN(E_FAIL);
                }
                m_state = ProjectionState::Initializing;
                m_liveParts.fetch_add(1, std::memory_order_relaxed);
            }

            auto* projection = Projection::ConstructInPlace(&m_projection, m_outer, *this);
            auto releaseInitialReference = wil::scope_exit([projection] { projection->NonDelegatingRelease(); });
            IFC_RETURN(ctl::ComObjectBase::CreateInstanceBase(static_cast<ctl::ComBase*>(projection)));
            // EventArgs holds a native reference until shutdown or projection destruction.
            static_cast<EventArgs*>(projection)->SetEventState(&m_native);

            if (m_outer)
            {
                IFC_RETURN(projection->NonDelegatingQueryInterface(IID_IInspectable, reinterpret_cast<void**>(result)));
            }
            else
            {
                *result = ctl::as_iinspectable(static_cast<ctl::ComBase*>(projection));
                releaseInitialReference.release();
            }

            {
                auto lock = wil::AcquireSRWLockExclusive(&m_lock);
                m_weakProjection = projection->GetProjectionWeakReference();
                m_state = ProjectionState::Active;
            }
            return S_OK;
        }

        void DestroyNative() override
        {
            m_native.~TNative();
            ReleasePart();
        }

        void DestroyProjection()
        {
            {
                auto lock = wil::AcquireSRWLockExclusive(&m_lock);
                m_state = ProjectionState::Disconnecting;
                m_weakProjection.Reset();
            }

            m_projection.~Projection();

            {
                auto lock = wil::AcquireSRWLockExclusive(&m_lock);
                m_state = m_outer ? ProjectionState::Closed : ProjectionState::Vacant;
            }
            ReleasePart();
        }

        void ReleasePart()
        {
            if (m_liveParts.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }

        // The native member is placement-constructed and the projection is lazy.
#pragma warning(suppress: 4582)
        union { TNative m_native; };
#pragma warning(suppress: 4582)
        union { Projection m_projection; };
        IInspectable* const m_outer;
        SRWLOCK m_lock = SRWLOCK_INIT;
        ctl::ComPtr<IWeakReference> m_weakProjection;
        ProjectionState m_state = ProjectionState::Vacant;
        std::atomic<unsigned int> m_liveParts{ 1 };
    };
}
