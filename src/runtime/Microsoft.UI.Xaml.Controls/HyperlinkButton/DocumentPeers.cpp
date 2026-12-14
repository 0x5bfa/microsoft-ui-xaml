// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include <winrt/Windows.System.h>
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TextBlockAutomationPeer/TextBlockAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockAutomationPeer/RichTextBlockAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlockOverflow/RichTextBlockOverflow.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockOverflowAutomationPeer/RichTextBlockOverflowAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Image/Image.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ImageAutomationPeer/ImageAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/HyperlinkButton/HyperlinkButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/HyperlinkButtonAutomationPeer/HyperlinkButtonAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TextBlock::Peer TextBlock::OnCreateAutomationPeer()
    {
        return Automation::Peers::TextBlockAutomationPeer(self().as<Controls::TextBlock>());
    }

    RichTextBlock::Peer RichTextBlock::OnCreateAutomationPeer()
    {
        return Automation::Peers::RichTextBlockAutomationPeer(self().as<Controls::RichTextBlock>());
    }

    RichTextBlockOverflow::Peer RichTextBlockOverflow::OnCreateAutomationPeer()
    {
        return Automation::Peers::RichTextBlockOverflowAutomationPeer(self().as<Controls::RichTextBlockOverflow>());
    }

    Image::Peer Image::OnCreateAutomationPeer()
    {
        return Automation::Peers::ImageAutomationPeer(self().as<Controls::Image>());
    }

    HyperlinkButton::Peer HyperlinkButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::HyperlinkButtonAutomationPeer(self().as<Controls::HyperlinkButton>());
    }

    void HyperlinkButton::clicked()
    {
        if (auto uri = NavigateUri()) winrt::Windows::System::Launcher::LaunchUriAsync(uri);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring TextBlockAutomationPeer::GetNameCore()
    {
        if (auto label = FrameworkElementAutomationPeer::GetNameCore(); !label.empty()) return label;
        if (auto target = Owner().try_as<Controls::TextBlock>())
        {
            auto text = target;
            if (text) return text.Text();
        }
        return {};
    }

    hstring RichTextBlockAutomationPeer::GetNameCore()
    {
        if (auto label = FrameworkElementAutomationPeer::GetNameCore(); !label.empty()) return label;
        if (auto target = Owner().try_as<Controls::RichTextBlock>())
        {
            auto text = get_self<Controls::implementation::RichTextBlock>(target)->presenter();
            if (text) return text.Text();
        }
        return {};
    }

    hstring RichTextBlockOverflowAutomationPeer::GetNameCore()
    {
        if (auto label = FrameworkElementAutomationPeer::GetNameCore(); !label.empty()) return label;
        if (auto target = Owner().try_as<Controls::RichTextBlockOverflow>())
        {
            auto text = get_self<Controls::implementation::RichTextBlockOverflow>(target)->body.get();
            if (text) return text.Text();
        }
        return {};
    }

    void HyperlinkButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }
}
