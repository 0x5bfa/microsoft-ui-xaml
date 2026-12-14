// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using DocumentPattern = mux::runtime::tracker_ref<Automation::Provider::ITextProvider>;
    Automation::Provider::ITextProvider document_pattern(Peers::AutomationPeer const& peer, DocumentPattern& cache);
    collections::IVector<Peers::AutomationPeer> document_children(Peers::AutomationPeer const& peer, DocumentPattern& cache);

    template<class Base>
    struct TextDocumentPeer : Base
    {
        using Peer = Peers::AutomationPeer;

        mux::runtime::Object GetPatternCore(Peers::PatternInterface const& kind) override
        {
            if (kind == Peers::PatternInterface::Text)
                return document_pattern(this->get_strong().template as<Peer>(), textPattern);
            return Base::GetPatternCore(kind);
        }

        collections::IVector<Peer> GetChildrenCore() override
        {
            // The presenter's TextBlock is a layout detail of a rich text view.
            return document_children(this->get_strong().template as<Peer>(), textPattern);
        }

        Peer GetPeerFromPointCore(winrt::Windows::Foundation::Point const& point) override
        {
            auto bounds = this->GetBoundingRectangle();
            if (point.X < bounds.X || point.X >= bounds.X + bounds.Width ||
                point.Y < bounds.Y || point.Y >= bounds.Y + bounds.Height) return nullptr;
            for (auto const& child : GetChildrenCore())
            {
                auto r = child.GetBoundingRectangle();
                if (point.X >= r.X && point.X < r.X + r.Width && point.Y >= r.Y && point.Y < r.Y + r.Height)
                    return child;
            }
            return this->get_strong().template as<Peer>();
        }

        mux::runtime::Object GetFocusedElementCore() override
        {
            for (auto const& child : GetChildrenCore()) if (child.HasKeyboardFocus()) return child;
            return Base::GetFocusedElementCore();
        }

    private:
        DocumentPattern textPattern{ this->tracking };
    };
}
