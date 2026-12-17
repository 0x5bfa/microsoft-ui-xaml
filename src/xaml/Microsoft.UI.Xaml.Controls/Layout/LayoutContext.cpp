// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.LayoutContext.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    LayoutContext::Object LayoutContext::LayoutState() { return overridable().LayoutStateCore(); }

    void LayoutContext::LayoutState(Object const& value) { overridable().LayoutStateCore(value); }

    LayoutContext::Object LayoutContext::LayoutStateCore() { return state.get(); }

    void LayoutContext::LayoutStateCore(Object const& value) { state.set(value); }
}
