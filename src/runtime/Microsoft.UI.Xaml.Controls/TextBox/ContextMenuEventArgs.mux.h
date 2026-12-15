// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ContextMenuEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContextMenuEventArgs : ContextMenuEventArgsT<ContextMenuEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        explicit ContextMenuEventArgs(mux::runtime::Object const& sender, double x, double y) : x(x), y(y) { original.set(sender); }
        double CursorLeft() const { return x; }
        double CursorTop() const { return y; }
        bool Handled() const { return flag; }
        void Handled(bool value) { flag = value; }
    private:
        double const x;
        double const y;
        bool flag{};
    };
}
