// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Hosting.XamlSourceFocusNavigationRequest.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    XamlSourceFocusNavigationRequest::XamlSourceFocusNavigationRequest(Direction reason, Rect const& hint , guid const& id ) :
            reason(reason), hint(hint), id(id)
        {
            if (id == guid{}) check_hresult(CoCreateGuid(reinterpret_cast<GUID*>(&this->id)));
        }

    XamlSourceFocusNavigationRequest::Direction XamlSourceFocusNavigationRequest::Reason() { return reason; }

    XamlSourceFocusNavigationRequest::Rect XamlSourceFocusNavigationRequest::HintRect() { return hint; }

    guid XamlSourceFocusNavigationRequest::CorrelationId() { return id; }
}
