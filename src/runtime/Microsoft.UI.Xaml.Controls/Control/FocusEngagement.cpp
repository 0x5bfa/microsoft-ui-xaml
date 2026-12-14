// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/FocusEngagedEventArgs/FocusEngagedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/FocusDisengagedEventArgs/FocusDisengagedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManager/FocusNavigation.h"

namespace mux::runtime
{
    xaml::Controls::Control engaged_control(Visual current)
    {
        while (current)
        {
            if (auto item = current.try_as<xaml::Controls::Control>(); item && item.IsFocusEngaged()) return item;
            current = xaml::implementation::UIElement::node(current).visual_parent();
        }
        return nullptr;
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void Control::RemoveFocusEngagement()
    {
        if (IsFocusEngaged()) IsFocusEngaged(false);
    }

    void Control::engagement_changed()
    {
        auto owner = host();
        if (!owner) return;
        auto control = self().as<Controls::Control>();
        if (!IsFocusEngaged())
        {
            if (!std::exchange(engaged, false)) return;
            auto data = make_self<FocusDisengagedEventArgs>();
            data->original.set(control);
            using Args = Controls::FocusDisengagedEventArgs;
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::Control, Args>>(
                L"Microsoft.UI.Xaml.Controls.Control.FocusDisengaged", control, data.as<Args>());
            return;
        }
        auto focused = owner->focused.get();
        auto current = focused;
        while (current && current != control) current = node(current).visual_parent();
        if (!current || !IsFocusEngagementEnabled())
        {
            IsFocusEngaged(false);
            throw hresult_illegal_method_call();
        }
        engaged = true;
        auto data = make_self<FocusEngagedEventArgs>();
        data->original.set(control);
        using Args = Controls::FocusEngagedEventArgs;
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::Control, Args>>(
            L"Microsoft.UI.Xaml.Controls.Control.FocusEngaged", control, data.as<Args>());
        if (data->Handled() || !IsFocusEngaged() || !host() || host()->focused.get() != control) return;
        for (auto const& child : children())
        {
            auto target = Input::FocusManager::FindFirstFocusableElement(child).try_as<Xaml::UIElement>();
            if (target && target.Focus(Xaml::FocusState::Keyboard)) break;
        }
    }
}
