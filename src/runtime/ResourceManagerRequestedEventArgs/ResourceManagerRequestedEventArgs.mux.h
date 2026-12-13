// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ResourceManagerRequestedEventArgs.g.h"
#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ResourceManagerRequestedEventArgs : mux::runtime::Tracked<ResourceManagerRequestedEventArgs, ResourceManagerRequestedEventArgsT<ResourceManagerRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Manager = winrt::Microsoft::Windows::ApplicationModel::Resources::IResourceManager;
        static Manager request();
        Manager CustomResourceManager() { return manager.get(); }
        void CustomResourceManager(Manager const& value) { manager.set(value); }
    private:
        mux::runtime::tracker_ref<Manager> manager{ tracking };
    };
}
