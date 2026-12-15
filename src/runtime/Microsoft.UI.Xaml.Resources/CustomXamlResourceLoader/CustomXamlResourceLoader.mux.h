// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Resources.CustomXamlResourceLoader.g.h"

namespace winrt::Microsoft::UI::Xaml::Resources::implementation
{
    struct CustomXamlResourceLoader : mux::runtime::Tracked<CustomXamlResourceLoader,
        CustomXamlResourceLoaderT<CustomXamlResourceLoader, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        static Resources::CustomXamlResourceLoader Current();
        static void Current(Resources::CustomXamlResourceLoader const& value);

        IInspectable GetResource(hstring const&, hstring const&, hstring const&, hstring const&)
        {
            tracking.check_thread();
            // Only an application override supplies resources. The base contract returns E_NOTIMPL.
            throw hresult_not_implemented();
        }
    };
}

namespace mux::runtime::markup
{
    Object custom_resource(winrt::hstring const& resourceId, Object const& target, xaml::Markup::IXamlMember const& member);
}
