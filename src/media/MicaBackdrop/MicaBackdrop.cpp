// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.MicaBackdrop.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    UI::Composition::SystemBackdrops::MicaKind MicaBackdrop::DefaultKind()
    {
            return UI::Composition::SystemBackdrops::MicaKind::Base;
        }

    void MicaBackdrop::replaced(Property const& property, Object const& oldValue, Object const& value)
    {
            SystemBackdrop::replaced(property, oldValue, value);
            if (&property == &KindDescriptor) update_kind(Kind());
        }

    MicaBackdrop::Controller MicaBackdrop::create_controller()
    {
            UI::Composition::SystemBackdrops::MicaController controller;
            controller.Kind(Kind());
            return controller.as<Controller>();
        }
}
