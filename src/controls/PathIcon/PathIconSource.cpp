// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.PathIconSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::IconElement PathIconSource::CreateIconElementCore()
    {
            Controls::PathIcon icon;
            icon.Data(Data());
            return icon;
        }

    PathIconSource::Identifier PathIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
            if (key == DataProperty()) return Controls::PathIcon::DataProperty();
            return IconSource::GetIconElementPropertyCore(key);
        }
}
