// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ComboBoxTextSubmittedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ComboBoxTextSubmittedEventArgs : ComboBoxTextSubmittedEventArgsT<ComboBoxTextSubmittedEventArgs>
    {
        explicit ComboBoxTextSubmittedEventArgs(hstring const& text);
        hstring Text() const;
        bool Handled() const;
        void Handled(bool value);
    private:
        hstring const submittedText;
        bool handled{};
    };
}
