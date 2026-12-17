// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.DataErrorsChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct DataErrorsChangedEventArgs : DataErrorsChangedEventArgsT<DataErrorsChangedEventArgs>
    {
        explicit DataErrorsChangedEventArgs(hstring const& value);
        hstring PropertyName() const;
        void PropertyName(hstring const& value);
    private:
        hstring name;
    };
}
