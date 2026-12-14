// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/winrt/Host.h"

namespace mux::runtime::accelerators
{
    using List = winrt::Windows::Foundation::Collections::IVector<xaml::Input::KeyboardAccelerator>;
    using Args = xaml::Input::ProcessKeyboardAcceleratorEventArgs;

    struct Result
    {
        bool handled{};
        bool keepTextInput{};
    };

    bool invoke_automation(Visual const& owner);
    Identifier collection_property();
    List collection(Visual const& owner);
    void connected(Visual const& owner);
    Modifiers current_modifiers();
    Result process(Visual const& element, Key key, Modifiers modifiers);
    bool global(xaml::XamlRoot const& root, Key key, Modifiers modifiers);
    void try_invoke(Visual const& element, Args const& args);
    void on_process(Visual const& element, Args const& args);
    winrt::hstring display_text(Visual const& element);
    winrt::hstring tooltip(Visual const& placementTarget);
}
