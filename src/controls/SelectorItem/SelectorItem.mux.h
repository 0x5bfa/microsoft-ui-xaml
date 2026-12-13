// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.SelectorItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct SelectorItem : generated::SelectorItemT<SelectorItem>
    {
        void attach(Primitives::Selector const&);
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const& e) override { OnPointerCaptureLost(e); }
        void update_state(bool) override;
    protected:
        weak_ref<Primitives::Selector> selector;
        bool pointerOver{}, pressed{};
    };
}
