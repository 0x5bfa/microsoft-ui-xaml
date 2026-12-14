// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.PersonPictureAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PersonPictureAutomationPeer : generated::PersonPictureAutomationPeerT<PersonPictureAutomationPeer>
    {
        explicit PersonPictureAutomationPeer(Controls::PersonPicture const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Text; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::PersonPicture>()); }
    };
}
