// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/FrameworkTemplate/FrameworkTemplate.mux.h"

#include "Controls.ItemsPanelTemplate.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsPanelTemplate : ItemsPanelTemplateT<ItemsPanelTemplate, Xaml::implementation::FrameworkTemplate>
    {
        std::function<Controls::Panel()> build;
    };
}
