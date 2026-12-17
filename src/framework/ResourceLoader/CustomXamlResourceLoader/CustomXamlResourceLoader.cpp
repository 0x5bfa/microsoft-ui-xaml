// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "CustomXamlResourceLoader.h"

namespace winrt::Microsoft::UI::Xaml::Resources::implementation
{
    namespace
    {
        using Loader = Resources::CustomXamlResourceLoader;
        thread_local Loader current{ nullptr };
        thread_local event_token shutdown{};

        void observe_shutdown()
        {
            if (shutdown) return;
            if (auto queue = UI::Dispatching::DispatcherQueue::GetForCurrentThread())
            {
                shutdown = queue.ShutdownStarting([](auto const& sender, auto const&)
                {
                    sender.ShutdownStarting(std::exchange(shutdown, event_token{}));
                    current = nullptr;
                });
            }
        }
    }

    Loader CustomXamlResourceLoader::Current()
    {
        if (current) observe_shutdown();
        return current;
    }

    void CustomXamlResourceLoader::Current(Loader const& value)
    {
        if (value) observe_shutdown();
        current = value;
    }

    winrt::Windows::Foundation::IInspectable CustomXamlResourceLoader::GetResource(hstring const&, hstring const&, hstring const&, hstring const&)
    {
        tracking.check_thread();
        // Only an application override supplies resources. The base contract returns E_NOTIMPL.
        throw hresult_not_implemented();
    }
}

namespace mux::runtime::markup
{
    using namespace winrt;

    Object custom_resource(hstring const& resourceId, Object const& target, xaml::Markup::IXamlMember const& member)
    {
        auto loader = xaml::Resources::implementation::CustomXamlResourceLoader::Current();
        if (!loader) throw hresult_illegal_method_call(L"No custom resource loader set.");
        if (!member) throw hresult_invalid_argument();
        auto type = member.Type();
        if (!type) throw hresult_invalid_argument();

        // Optimized style setters have no instance yet. For a supplied root, use
        // its actual runtime class even when the parser has no type token.
        hstring objectType;
        if (target) objectType = get_class_name(target);
        else if (auto owner = member.TargetType()) objectType = owner.FullName();
        else throw hresult_invalid_argument();
        auto propertyType = type.FullName();
        if (propertyType == L"UInt8") propertyType = L"Byte";
        if (std::wstring_view(propertyType).find(L'.') == std::wstring_view::npos)
            propertyType = L"Windows.Foundation." + propertyType;
        return loader.as<xaml::Resources::ICustomXamlResourceLoaderOverrides>().GetResource(
            resourceId, objectType, member.Name(), propertyType);
    }
}
