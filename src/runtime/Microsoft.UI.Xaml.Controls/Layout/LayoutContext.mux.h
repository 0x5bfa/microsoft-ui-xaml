// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.LayoutContext.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct LayoutContext : generated::LayoutContextT<LayoutContext>
    {
        Object LayoutState() { return overridable().LayoutStateCore(); }
        void LayoutState(Object const& value) { overridable().LayoutStateCore(value); }
        virtual Object LayoutStateCore() { return state.get(); }
        virtual void LayoutStateCore(Object const& value) { state.set(value); }
        weak_ref<Controls::ItemsRepeater> repeater;
        weak_ref<Controls::Panel> panel;
        mux::runtime::tracker_ref<Object> state{ tracking };
    };
}
