// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarIsStencilButtonCheckedChangedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarIsStencilButtonCheckedChangedEventArgs :
        generated::InkToolbarIsStencilButtonCheckedChangedEventArgsT<InkToolbarIsStencilButtonCheckedChangedEventArgs>
    {
        InkToolbarIsStencilButtonCheckedChangedEventArgs() = default;
        InkToolbarIsStencilButtonCheckedChangedEventArgs(
            Controls::InkToolbarStencilButton const& button,
            Controls::InkToolbarStencilKind kind)
            : m_stencilButton(button), m_stencilKind(kind) {}

        Controls::InkToolbarStencilButton StencilButton() { return m_stencilButton; }
        Controls::InkToolbarStencilKind StencilKind() { return m_stencilKind; }

    private:
        Controls::InkToolbarStencilButton m_stencilButton{ nullptr };
        Controls::InkToolbarStencilKind m_stencilKind{ Controls::InkToolbarStencilKind::Ruler };
    };
}
