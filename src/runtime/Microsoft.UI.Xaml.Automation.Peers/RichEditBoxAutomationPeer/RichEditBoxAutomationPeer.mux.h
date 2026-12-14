// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.RichEditBoxAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RichEditBoxAutomationPeer : RichEditBoxAutomationPeerT<RichEditBoxAutomationPeer, FrameworkElementAutomationPeer,
        Automation::Provider::ITextProvider, Automation::Provider::ITextProvider2, Automation::Provider::ITextEditProvider>
    {
        using Range = Automation::Provider::ITextRangeProvider;
        explicit RichEditBoxAutomationPeer(Controls::RichEditBox const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        hstring GetClassNameCore() override { return L"RichEditBox"; }
        Type GetAutomationControlTypeCore() override { return Type::Edit; }
        Object GetPatternCore(Pattern const&) override;
        hstring GetNameCore() override;
        hstring GetHelpTextCore() override;
        bool HasKeyboardFocusCore() override;
        collections::IIterable<Peer> GetDescribedByCore() override;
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
        Controls::RichEditBox control();
        Peers::TextBoxAutomationPeer view_peer();
    };
}
