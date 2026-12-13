// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.XamlUICommand.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct XamlUICommand : generated::XamlUICommandT<XamlUICommand>
    {
        template<class Base> struct Factory : Base
        {
            Object ActivateInstance() const { return typename Base::instance_type{}; }
        };

        Object initial(Property const&) override;
        bool CanExecute(Object const& parameter);
        void Execute(Object const& parameter);
        void NotifyCanExecuteChanged();
    };
}
