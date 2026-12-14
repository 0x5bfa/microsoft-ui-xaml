// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/XamlUICommand.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/CanExecuteRequestedEventArgs/CanExecuteRequestedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ExecuteRequestedEventArgs/ExecuteRequestedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    XamlUICommand::Object XamlUICommand::initial(Property const& key)
    {
        if (&key != &KeyboardAcceleratorsDescriptor) return DependencyObject::initial(key);
        // GetValue and the typed getter must return the same on-demand list.
        auto accelerators = make<mux::runtime::ObjectVector<Input::KeyboardAccelerator>>();
        initialize(key, accelerators);
        return accelerators;
    }

    bool XamlUICommand::CanExecute(Object const& parameter)
    {
        tracking.check_thread();
        auto sender = get_strong().as<Input::XamlUICommand>();
        auto args = make<CanExecuteRequestedEventArgs>(parameter);
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Input::XamlUICommand, Input::CanExecuteRequestedEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Input.XamlUICommand.CanExecuteRequested", sender, args);

        // Handlers can replace Command. Always query the current child, even
        // if a handler has already vetoed the parent's request.
        bool allowed = args.CanExecute();
        if (auto child = Command())
        {
            bool childAllowed = child.CanExecute(parameter);
            allowed = allowed && childAllowed;
        }
        return allowed;
    }

    void XamlUICommand::Execute(Object const& parameter)
    {
        tracking.check_thread();
        auto sender = get_strong().as<Input::XamlUICommand>();
        auto args = make<ExecuteRequestedEventArgs>(parameter);
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Input::XamlUICommand, Input::ExecuteRequestedEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Input.XamlUICommand.ExecuteRequested", sender, args);
        if (auto child = Command()) child.Execute(parameter);
    }

    void XamlUICommand::NotifyCanExecuteChanged()
    {
        tracking.check_thread();
        auto sender = get_strong().as<Input::XamlUICommand>();
        using Handler = winrt::Windows::Foundation::EventHandler<Object>;
        raise<Handler>(L"Microsoft.UI.Xaml.Input.XamlUICommand.CanExecuteChanged", sender, nullptr);
    }
}
