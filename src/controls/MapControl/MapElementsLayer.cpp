// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.MapElementsLayer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    MapElementsLayer::MapElementsLayer()
    {
            MapElements(make<MapVector<Controls::MapElement>>());
        }

    void MapElementsLayer::raise_click(Controls::MapElementClickEventArgs const& args)
    {
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::MapElementsLayer, Controls::MapElementClickEventArgs>;
            raise<Handler>(L"Microsoft.UI.Xaml.Controls.MapElementsLayer.MapElementClick",
                get_strong().as<Controls::MapElementsLayer>(), args);
        }
}
