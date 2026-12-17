// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.LayoutContext.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct LayoutContext : generated::LayoutContextT<LayoutContext>
    {
        Object LayoutState();
        void LayoutState(Object const& value);
        virtual Object LayoutStateCore();
        virtual void LayoutStateCore(Object const& value);
        weak_ref<Controls::ItemsRepeater> repeater;
        weak_ref<Controls::Panel> panel;
        mux::runtime::tracker_ref<Object> state{ tracking };
    };
}
