// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime::markup
{
    using Namespaces = std::map<winrt::hstring, winrt::hstring>;

    xaml::Markup::IXamlMember target_member(Identifier const& property);
    Object provide_value(Object const& extension, Object const& target, xaml::Markup::IXamlMember const& member,
        Object const& root, winrt::Windows::Foundation::Uri const& baseUri,
        xaml::Markup::IXamlMetadataProvider const& provider = nullptr, Namespaces const& namespaces = {});
}
