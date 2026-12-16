// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "XamlTypeInfo.XamlControlsTabularXamlMetaDataProvider.g.h"
#include "runtime/Microsoft.UI.Xaml.XamlTypeInfo/Metadata/Metadata.h"

namespace winrt::Microsoft::UI::Xaml::XamlTypeInfo::implementation
{
    struct XamlControlsTabularXamlMetaDataProvider : mux::runtime::markup::Provider<XamlControlsTabularXamlMetaDataProviderT<XamlControlsTabularXamlMetaDataProvider>, true>
    {
    };
}
