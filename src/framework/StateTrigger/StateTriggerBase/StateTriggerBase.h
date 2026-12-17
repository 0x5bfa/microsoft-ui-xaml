// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "StateTriggerBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct StateTriggerBase : generated::StateTriggerBaseT<StateTriggerBase>
    {
        bool active{};
        void SetActive(bool value);
        void observe(Xaml::FrameworkElement const& root);
        void changed(Property const&) override;
    private:
        void invalidate();
        std::vector<weak_ref<Xaml::FrameworkElement>> roots;
    };
}
