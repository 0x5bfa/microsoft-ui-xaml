// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.PersonPictureAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PersonPictureAutomationPeer::PersonPictureAutomationPeer(Controls::PersonPicture const& value) { owner = value; }

    PersonPictureAutomationPeer::Type PersonPictureAutomationPeer::GetAutomationControlTypeCore() { return Type::Text; }

    hstring PersonPictureAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::PersonPicture>()); }
}
