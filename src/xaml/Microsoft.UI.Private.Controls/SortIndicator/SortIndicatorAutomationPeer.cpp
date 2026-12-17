// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.SortIndicatorAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    SortIndicatorAutomationPeer::SortIndicatorAutomationPeer(Controls::SortIndicator const& element) { owner = element; }

    Type SortIndicatorAutomationPeer::GetAutomationControlTypeCore() { return Type::Image; }

    hstring SortIndicatorAutomationPeer::GetClassNameCore() { return L"SortIndicator"; }
}
