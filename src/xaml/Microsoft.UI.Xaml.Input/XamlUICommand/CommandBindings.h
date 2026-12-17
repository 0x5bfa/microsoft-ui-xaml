// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime::commanding
{
    // Call on Command changes with the target's Content, Text or Label DP
    // and, for controls that display icons, their Icon DP.
    void update_bindings(xaml::FrameworkElement const& target, Object const& previous, Object const& next,
        Identifier const& label, Identifier const& icon = nullptr);
    void validate_for_tree(xaml::Input::ICommand const& command);
}
