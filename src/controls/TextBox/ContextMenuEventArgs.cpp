// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ContextMenuEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ContextMenuEventArgs::ContextMenuEventArgs(mux::runtime::Object const& sender, double x, double y) : x(x), y(y) { original.set(sender); }

    double ContextMenuEventArgs::CursorLeft() const { return x; }

    double ContextMenuEventArgs::CursorTop() const { return y; }

    bool ContextMenuEventArgs::Handled() const { return flag; }

    void ContextMenuEventArgs::Handled(bool value) { flag = value; }
}
