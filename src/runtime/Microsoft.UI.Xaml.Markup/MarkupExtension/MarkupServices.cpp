// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "MarkupExtension.mux.h"
#include "MarkupServices.h"
#include "runtime/Microsoft.UI.Xaml.Markup/ProvideValueTargetProperty/ProvideValueTargetProperty.mux.h"
#include "runtime/Microsoft.UI.Xaml.XamlTypeInfo/Metadata/Metadata.h"

namespace mux::runtime::markup
{
    using namespace winrt;
    namespace
    {
        namespace api = xaml::Markup;
        using Uri = winrt::Windows::Foundation::Uri;
        using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;

        struct ParserServices : Tracked<ParserServices, implements<ParserServices, xaml::IXamlServiceProvider,
            api::IProvideValueTarget, api::IRootObjectProvider, api::IUriContext, api::IXamlTypeResolver,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
        {
            ParserServices(Object const& targetObject, api::IXamlMember const& member, Object const& rootObject,
                Uri const& base, api::IXamlMetadataProvider const& metadata, Namespaces const& prefixes) :
                property(make<api::implementation::ProvideValueTargetProperty>(member)), uri(base), namespaces(prefixes)
            {
                target.set(targetObject);
                root.set(rootObject);
                provider.set(metadata);
            }

            Object GetService(TypeName const& type)
            {
                tracking.check_thread();
                if (type.Name == name_of<api::IProvideValueTarget>() || type.Name == name_of<api::IRootObjectProvider>() ||
                    type.Name == name_of<api::IUriContext>() || type.Name == name_of<api::IXamlTypeResolver>())
                    return get_strong().as<Object>();
                return nullptr;
            }

            Object TargetObject() { tracking.check_thread(); return target.get(); }
            Object TargetProperty() { tracking.check_thread(); return property; }
            Object RootObject() { tracking.check_thread(); return root.get(); }
            Uri BaseUri() { tracking.check_thread(); return uri; }

            TypeName Resolve(hstring const& qualifiedName)
            {
                tracking.check_thread();
                std::wstring_view name(qualifiedName);
                auto separator = name.find(L':');
                hstring prefix;
                if (separator != name.npos)
                {
                    prefix = hstring(name.substr(0, separator));
                    name.remove_prefix(separator + 1);
                    if (prefix.empty() || name.find(L':') != name.npos) throw hresult_error(E_FAIL, qualifiedName);
                }
                if (name.empty()) throw hresult_error(E_FAIL, qualifiedName);

                std::wstring_view ns;
                if (auto it = namespaces.find(prefix); it != namespaces.end()) ns = it->second;
                else if (!prefix.empty()) throw hresult_error(E_FAIL, qualifiedName);
                if (ns == L"http://schemas.microsoft.com/winfx/2006/xaml")
                {
                    for (std::wstring_view primitive : { L"Object", L"String", L"Boolean", L"Int32", L"Double" })
                        if (primitive == name) return { hstring(name), Kind::Primitive };
                }
                if (ns.empty() || ns == L"http://schemas.microsoft.com/client/2007" ||
                    ns == L"http://schemas.microsoft.com/winfx/2006/xaml/presentation")
                {
                    static constexpr std::wstring_view known[]{
#include "WinUI.xamlNames.g.inl"
                    };
                    for (auto full : known)
                        if (full.substr(full.rfind(L'.') + 1) == name)
                            return { hstring(full), Kind::Metadata };
                }
                if (ns.starts_with(L"using:")) ns.remove_prefix(6);
                auto fullName = ns.empty() ? hstring(name) : hstring(ns) + L"." + hstring(name);
                auto metadata = provider.get();
                for (auto const& candidate : { fullName, fullName + L"Extension" })
                {
                    auto type = resolve(candidate);
                    if (!type && metadata) type = metadata.GetXamlType(candidate);
                    if (type && (candidate == fullName || type.IsMarkupExtension())) return type.UnderlyingType();
                }
                throw hresult_error(E_FAIL, qualifiedName);
            }

        private:
            tracker_ref<Object> target{ tracking }, root{ tracking };
            tracker_ref<api::IXamlMetadataProvider> provider{ tracking };
            api::ProvideValueTargetProperty property;
            Uri uri;
            Namespaces namespaces;
        };
    }

    xaml::Markup::IXamlMember target_member(Identifier const& property)
    {
        auto& key = descriptor(property);
        if (auto owner = resolve(key.owner))
            if (auto member = owner.GetMember(hstring(key.name))) return member;
        throw hresult_invalid_argument(hstring(key.name));
    }

    Object provide_value(Object const& extension, Object const& target, xaml::Markup::IXamlMember const& member,
        Object const& root, Uri const& baseUri, xaml::Markup::IXamlMetadataProvider const& provider, Namespaces const& namespaces)
    {
        if (!extension || !member) throw hresult_invalid_argument();
        auto services = make<ParserServices>(target, member, root, baseUri, provider, namespaces);
        return extension.as<xaml::Markup::IMarkupExtensionOverrides>().ProvideValue(services);
    }
}
