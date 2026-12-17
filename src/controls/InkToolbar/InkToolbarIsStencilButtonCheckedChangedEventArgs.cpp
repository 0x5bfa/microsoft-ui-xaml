// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InkToolbarIsStencilButtonCheckedChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkToolbarIsStencilButtonCheckedChangedEventArgs::InkToolbarIsStencilButtonCheckedChangedEventArgs(
            Controls::InkToolbarStencilButton const& button,
            Controls::InkToolbarStencilKind kind) : m_stencilButton(button), m_stencilKind(kind) {}

    Controls::InkToolbarStencilButton InkToolbarIsStencilButtonCheckedChangedEventArgs::StencilButton() { return m_stencilButton; }

    Controls::InkToolbarStencilKind InkToolbarIsStencilButtonCheckedChangedEventArgs::StencilKind() { return m_stencilKind; }
}
