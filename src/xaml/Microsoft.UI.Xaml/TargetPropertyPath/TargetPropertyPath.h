// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "TargetPropertyPath.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct TargetPropertyPath : mux::runtime::Tracked<TargetPropertyPath, TargetPropertyPathT<TargetPropertyPath, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Object = mux::runtime::Object;
        TargetPropertyPath() = default;
        explicit TargetPropertyPath(Xaml::DependencyProperty const& value) : property(value)
        {
            if (!value) throw hresult_invalid_argument();
        }
        Xaml::PropertyPath Path() { return path.get(); }
        void Path(Xaml::PropertyPath const& value) { path.set(value); property = nullptr; }
        Object Target() { return target.get(); }
        void Target(Object const& value) { target.set(value); }
        Xaml::DependencyProperty property{ nullptr };
        mux::runtime::tracker_ref<Xaml::PropertyPath> path{ tracking };
        mux::runtime::tracker_ref<Object> target{ tracking };
    };
}
