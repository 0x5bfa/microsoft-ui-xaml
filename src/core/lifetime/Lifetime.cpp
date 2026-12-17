// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Lifetime.h"
#include "Diagnostics.h"

#include <mutex>
#include <utility>
#include <vector>

namespace mux::runtime
{
    using namespace winrt;
    using Queue = winrt::Microsoft::UI::Dispatching::DispatcherQueue;

    struct Thread
    {
        DWORD const id{ GetCurrentThreadId() };
        std::mutex mutex;
        Queue queue{ nullptr };
        Lifetime* pending{};
        std::atomic<bool> stopped{};

        void drain() noexcept
        {
            Lifetime* head;
            {
                std::scoped_lock lock(mutex);
                head = std::exchange(pending, nullptr);
            }
            while (head)
            {
                auto current = head;
                head = current->m_next;
                current->m_destroy(current->m_object);
            }
        }

        void finish() noexcept
        {
            Queue release{ nullptr };
            {
                std::scoped_lock lock(mutex);
                stopped = true;
                release = std::move(queue);
            }
            drain();
        }
    };

    namespace
    {
        struct Apartment
        {
            std::shared_ptr<Thread> current{ std::make_shared<Thread>() };
            ~Apartment() { current->finish(); }
        };

        thread_local Apartment apartment;

        struct Weak : implements<Weak, ::IWeakReference, no_weak_ref>
        {
            Weak(std::shared_ptr<std::atomic<bool>> visible, Lifetime::Resolve source) :
                visible(std::move(visible)), source(std::move(source)) {}

            HRESULT __stdcall Resolve(REFIID iid, ::IInspectable** result) noexcept override
            {
                if (!result) return E_POINTER;
                *result = nullptr;
                if (!visible->load()) return S_OK;
                return source(iid, reinterpret_cast<void**>(result));
            }

            std::shared_ptr<std::atomic<bool>> visible;
            Lifetime::Resolve source;
        };
    }

    struct Lifetime::Edge
    {
        ::TrackerHandle__ token{};
        com_ptr<::IUnknown> strong;
        ::IReferenceTrackerTarget* managed{};
        Lifetime* native{};

        ~Edge()
        {
            if (managed) managed->ReleaseFromReferenceTracker();
        }

        void unlink() noexcept
        {
            if (native) --native->m_incoming;
            native = nullptr;
        }
    };

    // A native edge contributes one ordinary COM reference. A managed edge
    // holds a tracker reference instead, so the CLR can collect a CCW cycle.
    struct Graph : implements<Graph, ::IReferenceTrackerManager, no_weak_ref>
    {
        std::recursive_mutex guard;
        std::map<::ITrackerOwner*, Lifetime*> owners;
        com_ptr<::IReferenceTrackerHost> host;
        bool scanning{};

        static Graph& get()
        {
            static auto graph = make_self<Graph>();
            return *graph;
        }

        HRESULT __stdcall SetReferenceTrackerHost(::IReferenceTrackerHost* value) noexcept override
        {
            std::scoped_lock lock(guard);
            host.copy_from(value);
            return S_OK;
        }

        template<class Visitor>
        HRESULT visit(Lifetime& root, Visitor visitTarget) noexcept
        {
            // Intrusive work list. No allocations, recursion or duplicate
            // visits when walking shared children and native cycles during GC.
            if (root.m_marked) return S_OK;
            root.m_marked = true;
            Lifetime* work = &root;
            root.m_next = nullptr;
            while (work)
            {
                auto node = work;
                work = node->m_next;
                for (auto const& [handle, edge] : node->m_edges)
                {
                    if (edge->managed)
                    {
                        auto hr = visitTarget(edge->managed);
                        if (FAILED(hr)) return hr;
                    }
                    if (auto child = edge->native; child && !child->m_marked)
                    {
                        child->m_marked = true;
                        child->m_next = work;
                        work = child;
                    }
                }
            }
            return S_OK;
        }

        void reset() noexcept
        {
            for (auto [key, node] : owners) node->m_marked = false;
        }

        HRESULT protect(Lifetime& root) noexcept
        {
            return visit(root, [](auto target) { return target->Peg(); });
        }

        HRESULT __stdcall ReferenceTrackingStarted() noexcept override
        {
            std::scoped_lock lock(guard);
            scanning = true;
            reset();
            for (auto [key, node] : owners)
            {
                node->m_walked = false;
                for (auto const& [handle, edge] : node->m_edges)
                {
                    if (edge->managed) edge->managed->Unpeg();
                }
            }
            auto hr = traceRoots(nullptr);
            // A later FindTrackerTargets walk reuses m_marked. Keep the set
            // reached from native owners until all disconnects are processed.
            for (auto [key, node] : owners) node->m_reachable = node->m_marked;
            return hr;
        }

        HRESULT __stdcall FindTrackerTargetsCompleted(boolean failed) noexcept override
        {
            std::scoped_lock lock(guard);
            reset();
            for (auto [key, node] : owners)
            {
                if (failed || (!node->m_walked && node->m_sources))
                {
                    auto hr = protect(*node);
                    if (FAILED(hr)) return hr;
                }
            }
            return S_OK;
        }

        HRESULT __stdcall ReferenceTrackingCompleted() noexcept override
        {
            std::scoped_lock lock(guard);
            scanning = false;
            return S_OK;
        }

        HRESULT traceRoots(Thread* collecting) noexcept
        {
            // Releasing the temporary weak pin in m_rooted can synchronously
            // remove this node and its children. Do not retain an iterator.
            for (auto it = owners.begin(); it != owners.end();)
            {
                auto [key, node] = *it;
                bool keep = collecting && (node->m_thread.get() != collecting || node->m_sources || node->m_expected);
                if (!node->m_marked && (keep || node->m_rooted(node->m_expected + node->m_incoming, collecting != nullptr)))
                {
                    auto found = owners.find(key);
                    if (found != owners.end() && found->second == node)
                    {
                        auto hr = collecting ? visit(*node, [](auto) { return S_OK; }) : protect(*node);
                        if (FAILED(hr)) return hr;
                    }
                }
                it = owners.upper_bound(key);
            }
            return S_OK;
        }

        void collect(Thread* thread)
        {
            std::scoped_lock lock(guard);
            if (scanning) return;
            reset();
            check_hresult(traceRoots(thread));

            // Release after enumerating the entire graph. Removing one edge
            // can run arbitrary destructors and unregister multiple nodes.
            std::vector<com_ptr<::IUnknown>> releases;
            for (auto [key, node] : owners)
            {
                if (node->m_marked) continue;
                for (auto const& [handle, edge] : node->m_edges)
                {
                    if (edge->native && !edge->native->m_marked)
                    {
                        releases.emplace_back(std::move(edge->strong));
                        edge->unlink();
                    }
                }
            }
        }
    };

    void attach_dispatcher(Queue const& queue)
    {
        if (queue && !queue.HasThreadAccess()) throw hresult_wrong_thread();
        auto& thread = *apartment.current;
        std::scoped_lock lock(thread.mutex);
        if (thread.stopped) throw hresult_error(RO_E_CLOSED);
        thread.queue = queue;
    }

    size_t tracked_object_count()
    {
        auto& graph = Graph::get();
        std::scoped_lock lock(graph.guard);
        return graph.owners.size();
    }

    void collect_cycles() { Graph::get().collect(apartment.current.get()); }
    void drain_releases() { apartment.current->drain(); }
    void shutdown_thread()
    {
        collect_cycles();
        apartment.current->finish();
    }

    Lifetime::Lifetime(::ITrackerOwner* owner, RootCheck rooted) :
        m_owner(owner), m_thread(apartment.current), m_rooted(std::move(rooted)),
        m_visible(std::make_shared<std::atomic<bool>>(true))
    {
        if (m_thread->stopped) throw hresult_error(RO_E_CLOSED);
        auto& graph = Graph::get();
        std::scoped_lock lock(graph.guard);
        graph.owners.emplace(owner, this);
    }

    Lifetime::~Lifetime()
    {
        auto& graph = Graph::get();
        std::scoped_lock lock(graph.guard);
        graph.owners.erase(m_owner);
        for (auto const& [handle, edge] : m_edges) edge->unlink();
    }

    void Lifetime::check_thread() const
    {
        if (GetCurrentThreadId() != m_thread->id) throw hresult_wrong_thread();
        if (m_thread->stopped || m_closing) throw hresult_error(RO_E_CLOSED);
    }

    Queue Lifetime::dispatcher() const
    {
        std::scoped_lock lock(m_thread->mutex);
        return m_thread->queue;
    }

    void Lifetime::close(void* object, void (*destroy)(void*)) noexcept
    {
        auto& graph = Graph::get();
        {
            std::scoped_lock lock(graph.guard);
            m_visible->store(false);
            m_closing = true;
            graph.owners.erase(m_owner);
        }
        auto thread = m_thread;
        if (GetCurrentThreadId() != thread->id)
        {
            Queue queue{ nullptr };
            {
                std::scoped_lock lock(thread->mutex);
                if (!thread->stopped)
                {
                    m_object = object;
                    m_destroy = destroy;
                    m_next = std::exchange(thread->pending, this);
                    queue = thread->queue;
                    if (!queue) return;
                }
            }
            // Ownership has already moved to the UI thread. A refused
            // notification is harmless because shutdown drains the list.
            if (queue)
            {
                try { queue.TryEnqueue([thread] { thread->drain(); }); }
                catch (...) { /* Shutdown will drain the queue. */ }
                return;
            }
        }
        destroy(object);
    }

    HRESULT Lifetime::weak(Resolve source, ::IWeakReference** result) noexcept
    {
        if (!result) return E_POINTER;
        *result = nullptr;
        try
        {
            if (m_closing) return RO_E_CLOSED;
            *result = make_self<Weak>(m_visible, std::move(source)).detach();
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    }

    HRESULT Lifetime::create(::TrackerHandle* result) noexcept
    {
        if (!result) return E_POINTER;
        *result = nullptr;
        try
        {
            auto edge = std::make_unique<Edge>();
            auto handle = &edge->token;
            std::scoped_lock lock(Graph::get().guard);
            if (m_closing) return RO_E_CLOSED;
            m_edges.emplace(handle, std::move(edge));
            *result = handle;
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    }

    HRESULT Lifetime::remove(::TrackerHandle handle) noexcept
    {
        std::unique_ptr<Edge> old;
        {
            std::scoped_lock lock(Graph::get().guard);
            auto it = m_edges.find(handle);
            if (it == m_edges.end()) return E_INVALIDARG;
            old = std::move(it->second);
            old->unlink();
            m_edges.erase(it);
        }
        return S_OK;
    }

    HRESULT Lifetime::assign(::TrackerHandle handle, ::IUnknown* value) noexcept
    {
        Edge next;
        com_ptr<::ITrackerOwner> owner;
        if (value)
        {
            com_ptr<::IReferenceTrackerTarget> target;
            if (SUCCEEDED(value->QueryInterface(IID_PPV_ARGS(target.put()))))
            {
                target->AddRefFromReferenceTracker();
                next.managed = target.get();
                auto hr = target->Peg();
                if (FAILED(hr)) return hr;
            }
            else
            {
                next.strong.copy_from(value);
                value->QueryInterface(IID_PPV_ARGS(owner.put()));
            }
        }

        auto& graph = Graph::get();
        std::scoped_lock lock(graph.guard);
        auto it = m_edges.find(handle);
        if (it == m_edges.end()) return E_INVALIDARG;
        if (m_closing) return RO_E_CLOSED;
        auto& edge = *it->second;
        edge.unlink();
        std::swap(edge.strong, next.strong);
        std::swap(edge.managed, next.managed);
        if (auto child = graph.owners.find(owner.get()); child != graph.owners.end())
        {
            edge.native = child->second;
            ++edge.native->m_incoming;
        }
        return S_OK;
    }

    bool Lifetime::resolve(::TrackerHandle handle, ::IUnknown** result) noexcept
    {
        if (!result) return false;
        *result = nullptr;
        std::scoped_lock lock(Graph::get().guard);
        auto it = m_edges.find(handle);
        if (it == m_edges.end() || m_closing) return false;
        auto& edge = *it->second;
        if (edge.native && !edge.native->m_visible->load()) return false;
        if (edge.managed) return SUCCEEDED(edge.managed->QueryInterface(IID_PPV_ARGS(result)));
        edge.strong.copy_to(result);
        return true;
    }

    HRESULT Lifetime::find(::IFindReferenceTargetsCallback* callback) noexcept
    {
        if (!callback) return E_POINTER;
        auto& graph = Graph::get();
        std::scoped_lock lock(graph.guard);
        graph.reset();
        m_walked = true;
        return graph.visit(*this, [callback](auto target) { return callback->FoundTrackerTarget(target); });
    }

    HRESULT Lifetime::manager(::IReferenceTrackerManager** result) noexcept
    {
        if (!result) return E_POINTER;
        *result = &Graph::get();
        (*result)->AddRef();
        return S_OK;
    }

    HRESULT Lifetime::peg() noexcept
    {
        auto& graph = Graph::get();
        std::scoped_lock lock(graph.guard);
        graph.reset();
        return graph.protect(*this);
    }

    HRESULT Lifetime::connect(bool add) noexcept
    {
        auto& graph = Graph::get();
        std::scoped_lock lock(graph.guard);
        if (add)
        {
            if (m_closing) return RO_E_CLOSED;
            ++m_sources;
            m_visible->store(true);
        }
        else
        {
            if (!m_sources) return E_UNEXPECTED;
            if (--m_sources == 0 && graph.scanning && !m_reachable && !m_rooted(m_expected + m_incoming, false))
                m_visible->store(false);
        }
        return S_OK;
    }

    HRESULT Lifetime::account(bool add) noexcept
    {
        std::scoped_lock lock(Graph::get().guard);
        if (add) ++m_expected;
        else if (m_expected) --m_expected;
        else return E_UNEXPECTED;
        return S_OK;
    }
}
