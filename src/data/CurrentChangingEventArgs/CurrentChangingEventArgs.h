// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.CurrentChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct CurrentChangingEventArgs : CurrentChangingEventArgsT<CurrentChangingEventArgs>
    {
        explicit CurrentChangingEventArgs(bool cancelable = true);

        bool IsCancelable() const;
        bool Cancel() const;
        void Cancel(bool value);

    private:
        bool m_cancelable;
        bool m_cancel{};
    };
}
