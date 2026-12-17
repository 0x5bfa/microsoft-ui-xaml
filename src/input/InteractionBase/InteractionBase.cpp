// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "InteractionBase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    InteractionBase::Events InteractionBase::GetSupportedEvents() { return overridable().GetSupportedEventsCore(); }
}
