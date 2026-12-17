// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/CarouselPanel/CarouselPanel.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    Controls::implementation::ItemLayout::Options CarouselPanel::options()
    {
        auto result = Controls::implementation::VirtualizingPanel::options();
        auto combo = Controls::implementation::ItemLayout::owner_of(*this).try_as<Controls::ComboBox>();
        if (combo && combo.IsDropDownOpen() && !combo.IsEditable())
        {
            // The popup may be measured during PointerReleased or on the next
            // frame. Remember the opening device for the lifetime of the popup.
            if (!touchOpened)
            {
                auto fromCombo = [&](Visual target)
                {
                    for (; target; target = node(target).visual_parent())
                        if (target == combo) return true;
                    return false;
                };
                if (auto rootHost = host())
                {
                    using Device = UI::Input::PointerDeviceType;
                    bool touch = rootHost->lastTapDevice == Device::Touch && fromCombo(rootHost->lastTap.get());
                    for (auto const& entry : rootHost->pointers)
                    {
                        auto const& state = entry.second;
                        if (state->pointer && fromCombo(state->pressed.get()))
                            touch = state->pointer.PointerDeviceType() == Device::Touch;
                    }
                    touchOpened = touch;
                }
            }
            result.loop = touchOpened.value_or(false);
            result.selected = combo.SelectedIndex();
        }
        else touchOpened.reset();
        return result;
    }

    void CarouselPanel::changing_root(bool connected)
    {
        if (!connected)
        {
            touchOpened.reset();
            layout.period = 0;
        }
        Controls::implementation::VirtualizingPanel::changing_root(connected);
    }

    bool CarouselPanel::regular() { return false; }
}
