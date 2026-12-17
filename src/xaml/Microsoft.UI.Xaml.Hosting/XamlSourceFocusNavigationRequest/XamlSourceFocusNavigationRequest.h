// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.XamlSourceFocusNavigationRequest.g.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct XamlSourceFocusNavigationRequest : XamlSourceFocusNavigationRequestT<XamlSourceFocusNavigationRequest>
    {
        using Direction = Hosting::XamlSourceFocusNavigationReason;
        using Rect = winrt::Windows::Foundation::Rect;
        XamlSourceFocusNavigationRequest(Direction reason, Rect const& hint = {}, guid const& id = {});
        Direction Reason();
        Rect HintRect();
        guid CorrelationId();
        Direction reason;
        Rect hint;
        guid id;
    };
}
