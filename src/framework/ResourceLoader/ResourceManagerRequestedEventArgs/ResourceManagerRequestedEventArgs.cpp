// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_STARTUP)
    ResourceManagerRequestedEventArgs::Manager ResourceManagerRequestedEventArgs::request()
    {
        namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;
        if (state.manager) return state.manager;
        auto app = state.current;
        // A lookup in the event handler itself must not raise a second request.
        if (!app || state.requestingManager) return mrt::ResourceManager();
        state.requestingManager = true;
        struct Reset { ~Reset() { state.requestingManager = false; } } reset;
        auto args = make<ResourceManagerRequestedEventArgs>();
        get_self<Application>(*app)->m_ResourceManagerRequested(*app, args);
        auto manager = args.CustomResourceManager();
        if (!manager) manager = mrt::ResourceManager();
        if (app == state.current) state.manager = manager;
        return manager;
    }
#else
#include "ResourceManagerRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    ResourceManagerRequestedEventArgs::Manager ResourceManagerRequestedEventArgs::CustomResourceManager() { return manager.get(); }

    void ResourceManagerRequestedEventArgs::CustomResourceManager(Manager const& value) { manager.set(value); }
}
#endif
