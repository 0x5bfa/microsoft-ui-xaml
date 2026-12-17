// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DragUI.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void DragUI::SetContentFromDataPackage()
    {
            content.DragUIContentMode(UI::Input::DragDrop::DragUIContentMode::Auto);
        }
}
