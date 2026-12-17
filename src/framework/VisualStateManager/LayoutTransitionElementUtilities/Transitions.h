// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::implementation { struct UIElement; }

namespace mux::runtime::transitions
{
    using Node = xaml::implementation::UIElement;
    void present(Node&);
    bool unload(Node&);
    void interrupt_unload(Node&);
    void cancel(Node&);
}
