// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.GroupStyleSelector.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::GroupStyle GroupStyleSelector::SelectGroupStyle(IInspectable const& group, uint32_t level)
    {
            return get_strong().as<Controls::IGroupStyleSelectorOverrides>().SelectGroupStyleCore(group, level);
        }

    Controls::GroupStyle GroupStyleSelector::SelectGroupStyleCore(IInspectable const&, uint32_t) { return nullptr; }
}
