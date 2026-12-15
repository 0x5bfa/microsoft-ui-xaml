// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "XamlTypeInfo.XamlControlsXamlMetaDataProvider.g.h"
#include "runtime/Microsoft.UI.Xaml.XamlTypeInfo/Metadata/Metadata.h"

namespace winrt::Microsoft::UI::Xaml::XamlTypeInfo::implementation
{
    struct XamlControlsXamlMetaDataProvider : mux::runtime::markup::Provider<XamlControlsXamlMetaDataProviderT<XamlControlsXamlMetaDataProvider>, false>
    {
    };
}
