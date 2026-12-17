// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DataTemplateKey.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DataTemplateKey : mux::runtime::Tracked<DataTemplateKey, DataTemplateKeyT<DataTemplateKey, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Object = mux::runtime::Object;
        DataTemplateKey() = default;
        explicit DataTemplateKey(Object const& value);
        Object DataType();
        void DataType(Object const& value);
        mux::runtime::tracker_ref<Object> type{ tracking };
    };
}
