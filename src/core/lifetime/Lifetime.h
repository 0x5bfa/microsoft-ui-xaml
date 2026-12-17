// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <windows.h>
#include <weakreference.h>
#include <windows.ui.xaml.hosting.referencetracker.h>
#include <winrt/Microsoft.UI.Dispatching.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>

namespace mux::runtime
{
    struct Thread;
    struct Graph;

    // One entry per implementation root, shared by its entire class hierarchy.
    struct Lifetime
    {
        using RootCheck = std::function<bool(uint32_t expected, bool nativeCollection)>;
        Lifetime(::ITrackerOwner* owner, RootCheck rooted);
        ~Lifetime();
        Lifetime(Lifetime const&) = delete;
        Lifetime& operator=(Lifetime const&) = delete;

        HRESULT create(::TrackerHandle* result) noexcept;
        HRESULT remove(::TrackerHandle handle) noexcept;
        HRESULT assign(::TrackerHandle handle, ::IUnknown* value) noexcept;
        bool resolve(::TrackerHandle handle, ::IUnknown** result) noexcept;
        HRESULT find(::IFindReferenceTargetsCallback* callback) noexcept;
        HRESULT manager(::IReferenceTrackerManager** result) noexcept;
        HRESULT peg() noexcept;
        HRESULT connect(bool add) noexcept;
        HRESULT account(bool add) noexcept;
        void close(void* object, void (*destroy)(void*)) noexcept;
        void check_thread() const;
        winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher() const;
        using Resolve = std::function<HRESULT(REFIID, void**)>;
        HRESULT weak(Resolve source, ::IWeakReference** result) noexcept;

    private:
        friend struct Graph;
        friend struct Thread;
        struct Edge;
        ::ITrackerOwner* m_owner;
        std::shared_ptr<Thread> m_thread;
        RootCheck m_rooted;
        std::shared_ptr<std::atomic<bool>> m_visible;
        std::map<::TrackerHandle, std::unique_ptr<Edge>> m_edges;
        uint32_t m_expected{}, m_sources{}, m_incoming{};
        bool m_walked{}, m_marked{}, m_reachable{};
        std::atomic<bool> m_closing{};
        Lifetime* m_next{};
        void* m_object{};
        void (*m_destroy)(void*){};
    };

    void attach_dispatcher(winrt::Microsoft::UI::Dispatching::DispatcherQueue const& queue);
    void drain_releases();
    void collect_cycles();
    void shutdown_thread();

    // C++/WinRT owns the strong count and invalidates its weak source before
    // final_release. The public weak source also observes tracker disconnects.
    template<typename D, typename Base>
    struct Tracked : Base
    {
        Tracked() : tracking(static_cast<::ITrackerOwner*>(this), [this, pin = Base::get_weak()](uint32_t expected, bool nativeCollection)
        {
            // Only the CLR knows whether a managed outer is reachable. A
            // native cycle sweep must preserve every external aggregate.
            if (this->outer()) return nativeCollection;
            auto alive = pin.get();
            if (!alive) return false;
            // Only our pinned C++/WinRT root is sampled, with the weak pin
            // held. Discount the pin and this additional reference.
            auto count = this->NonDelegatingAddRef();
            this->NonDelegatingRelease();
            return count > expected + 2;
        }) {}

        Lifetime tracking;

        static void final_release(std::unique_ptr<D> value) noexcept
        {
            auto raw = value.release();
            raw->tracking.close(raw, [](void* object) { delete static_cast<D*>(object); });
        }

        HRESULT __stdcall GetWeakReference(::IWeakReference** result) noexcept override
        {
            try
            {
                return tracking.weak([source = Base::get_weak()](REFIID iid, void** out) -> HRESULT
                {
                    if (auto pin = source.get()) return pin->QueryInterface(iid, out);
                    *out = nullptr;
                    return S_OK;
                }, result);
            }
            catch (...) { return winrt::to_hresult(); }
        }

        template<typename T = D>
        winrt::weak_ref<T> public_weak()
        {
            winrt::weak_ref<T> result;
            winrt::check_hresult(GetWeakReference(reinterpret_cast<::IWeakReference**>(result.put())));
            return result;
        }

        winrt::weak_ref<D> get_weak() { return public_weak<D>(); }

        HRESULT __stdcall ConnectFromTrackerSource() noexcept override { return tracking.connect(true); }
        HRESULT __stdcall DisconnectFromTrackerSource() noexcept override { return tracking.connect(false); }
        HRESULT __stdcall AddRefFromTrackerSource() noexcept override { return tracking.account(true); }
        HRESULT __stdcall ReleaseFromTrackerSource() noexcept override { return tracking.account(false); }
        HRESULT __stdcall PegFromTrackerSource() noexcept override { return tracking.peg(); }
        HRESULT __stdcall GetReferenceTrackerManager(::IReferenceTrackerManager** result) noexcept override { return tracking.manager(result); }
        HRESULT __stdcall FindTrackerTargets(::IFindReferenceTargetsCallback* cb) noexcept override { return tracking.find(cb); }
        HRESULT __stdcall CreateTrackerHandle(::TrackerHandle* result) noexcept override { return tracking.create(result); }
        HRESULT __stdcall DeleteTrackerHandle(::TrackerHandle h) noexcept override { return tracking.remove(h); }
        HRESULT __stdcall SetTrackerValue(::TrackerHandle h, ::IUnknown* v) noexcept override { return tracking.assign(h, v); }
        boolean __stdcall TryGetSafeTrackerValue(::TrackerHandle h, ::IUnknown** v) noexcept override { return tracking.resolve(h, v); }
    };

    template<class T>
    struct tracker_ref
    {
        explicit tracker_ref(Lifetime& owner) : m_owner(owner) { winrt::check_hresult(owner.create(&m_handle)); }
        ~tracker_ref() { m_owner.remove(m_handle); }
        tracker_ref(tracker_ref const&) = delete;
        tracker_ref& operator=(tracker_ref const&) = delete;

        void set(T const& value)
        {
            winrt::check_hresult(m_owner.assign(m_handle, reinterpret_cast<::IUnknown*>(winrt::get_abi(value))));
        }

        T get() const
        {
            winrt::com_ptr<::IUnknown> value;
            if (!m_owner.resolve(m_handle, value.put())) throw winrt::hresult_error(RO_E_CLOSED);
            return value ? value.as<T>() : T{nullptr};
        }

    private:
        Lifetime& m_owner;
        ::TrackerHandle m_handle{};
    };
}
