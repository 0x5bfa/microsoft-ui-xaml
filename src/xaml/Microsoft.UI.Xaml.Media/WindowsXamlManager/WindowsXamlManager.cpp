// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ISLAND)
    WindowsXamlManager::Manager WindowsXamlManager::GetForCurrentThread()
    {
        // No live manager is observable from a shutdown completion callback.
        auto value = manager.get();
        if (value && get_self<WindowsXamlManager>(value)->shuttingDown) return nullptr;
        return value;
    }

    WindowsXamlManager::Manager WindowsXamlManager::InitializeForCurrentThread()
    {
        if (auto current = manager.get())
        {
            get_self<WindowsXamlManager>(current)->verify();
            return current;
        }
        auto queue = Queue::GetForCurrentThread();
        if (!queue) throw hresult_wrong_thread();
        Settings::implementation::XamlOptionalChanges::Lock();
        mux::runtime::attach_dispatcher(queue);
        // Count initialization as well as live queues. The previous UI thread
        // can shut down while this thread is activating XAML types.
        {
            std::scoped_lock lock(managerMutex);
            ++activeManagers;
        }
        try
        {
            auto value = make_self<WindowsXamlManager>();
            value->queue = queue;
            value->compositor = UI::Composition::Compositor();
            auto result = value.as<Manager>();
            manager = result;
            value->subscription = queue.FrameworkShutdownStarting([value](auto const&, Shutdown const& args)
            {
                value->shutdown(args);
            });
            try { Xaml::implementation::Application::initialize_island(); }
            catch (...)
            {
                queue.FrameworkShutdownStarting(value->subscription);
                throw;
            }
            return result;
        }
        catch (...)
        {
            manager = {};
            release_manager();
            throw;
        }
    }

    WindowsXamlManager& WindowsXamlManager::current()
    {
        return *get_self<WindowsXamlManager>(InitializeForCurrentThread());
    }

    void WindowsXamlManager::verify()
    {
        if (shuttingDown) throw hresult_error(RO_E_CLOSED);
        if (!queue.HasThreadAccess()) throw hresult_wrong_thread();
    }

    void WindowsXamlManager::shutdown(Shutdown const& args)
    {
        if (shuttingDown) return;
        auto pin = get_strong().as<Manager>();
        shuttingDown = true;
        queue.FrameworkShutdownStarting(subscription);
        frames.reset();
        std::exception_ptr failure;
        auto finish = [&failure](auto action)
        {
            try { action(); }
            catch (...) { if (!failure) failure = std::current_exception(); }
        };
        auto sources = std::move(roots);
        for (auto& weak : sources)
            if (auto source = weak.get()) finish([&] { source.Close(); });
        if (animations)
        {
            finish([&] { get_self<Xaml::Media::Animation::implementation::ConnectedAnimationService>(animations)->close(); });
            animations = nullptr;
        }
        focusEvents.reset();
        keyTips.reset();
        testHooks = nullptr;
        Xaml::implementation::Application::shutdown();
        compositor = nullptr;
        release_manager();
        finish([] { mux::runtime::shutdown_thread(); });
        finish([&] { completed(pin, make<XamlShutdownCompletedOnThreadEventArgs>(args)); });
        completed.clear();
        manager = {};
        queue = nullptr;
        if (failure) std::rethrow_exception(failure);
    }
#else
#include "Hosting.WindowsXamlManager.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    event_token WindowsXamlManager::XamlShutdownCompletedOnThread(Handler const& value) { return completed.add(value); }

    void WindowsXamlManager::XamlShutdownCompletedOnThread(event_token const& token) noexcept { completed.remove(token); }

    void WindowsXamlManager::Close() { if (!shuttingDown) verify(); }
}
#endif
