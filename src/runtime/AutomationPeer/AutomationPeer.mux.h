// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AutomationPeer : generated::AutomationPeerT<AutomationPeer>
    {
        using Pattern = Peers::PatternInterface;
        using Type = Peers::AutomationControlType;
        using Rect = winrt::Windows::Foundation::Rect;
        Object GetPattern(Pattern const& value) { return GetPatternCore(value); }
        virtual Object GetPatternCore(Pattern const&) { return nullptr; }
        Type GetAutomationControlType() { return GetAutomationControlTypeCore(); }
        virtual Type GetAutomationControlTypeCore() { return Type::Custom; }
        Rect GetBoundingRectangle() { return GetBoundingRectangleCore(); }
        virtual Rect GetBoundingRectangleCore();
        hstring GetClassName() { return GetClassNameCore(); }
        virtual hstring GetClassNameCore();
        hstring GetName() { return GetNameCore(); }
        virtual hstring GetNameCore();
        bool HasKeyboardFocus() { return HasKeyboardFocusCore(); }
        virtual bool HasKeyboardFocusCore();
        bool IsEnabled() { return IsEnabledCore(); }
        virtual bool IsEnabledCore();
        void SetFocus() { SetFocusCore(); }
        virtual void SetFocusCore();
        weak_ref<Xaml::UIElement> owner;
    };
}
