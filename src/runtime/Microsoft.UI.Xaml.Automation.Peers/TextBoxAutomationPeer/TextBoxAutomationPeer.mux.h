// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.TextBoxAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TextBoxAutomationPeer : TextBoxAutomationPeerT<TextBoxAutomationPeer, FrameworkElementAutomationPeer,
        Automation::Provider::IValueProvider, Automation::Provider::ITextProvider,
        Automation::Provider::ITextProvider2, Automation::Provider::ITextEditProvider>
    {
        using Range = Automation::Provider::ITextRangeProvider;
        explicit TextBoxAutomationPeer(Controls::TextBox const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        hstring GetClassNameCore() override { return L"TextBox"; }
        Type GetAutomationControlTypeCore() override { return Type::Edit; }
        Object GetPatternCore(Pattern const&) override;
        hstring GetNameCore() override;
        hstring GetHelpTextCore() override;
        hstring GetAccessKeyCore() override;
        collections::IIterable<Peer> GetDescribedByCore() override;
        bool IsReadOnly();
        hstring Value();
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(hstring const&);
        Automation::SupportedTextSelection SupportedTextSelection() { return Automation::SupportedTextSelection::Single; }
        Range DocumentRange();
        com_array<Range> GetSelection();
        com_array<Range> GetVisibleRanges();
        Range RangeFromPoint(Point const&);
        Range RangeFromChild(Provider const&);
        Range RangeFromAnnotation(Provider const&);
        Range GetCaretRange(bool&);
        Range GetActiveComposition();
        Range GetConversionTarget();
    private:
        Controls::TextBox editor();
        Range range(int32_t, int32_t);
        Range composition(bool);
        bool resolvingAccessKey{};
    };
}
