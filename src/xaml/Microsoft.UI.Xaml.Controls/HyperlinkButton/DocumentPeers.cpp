// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include <winrt/Windows.System.h>
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TextBlockAutomationPeer/TextBlockAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockAutomationPeer/RichTextBlockAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockOverflowAutomationPeer/RichTextBlockOverflowAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Image/Image.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ImageAutomationPeer/ImageAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/HyperlinkButton/HyperlinkButton.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/HyperlinkButtonAutomationPeer/HyperlinkButtonAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.cpp"
#undef WINUI_XAML_FROM_DOCUMENTPEERS

#define WINUI_XAML_FROM_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.cpp"
#undef WINUI_XAML_FROM_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlockOverflow.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_FROM_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/Image/Image.cpp"
#undef WINUI_XAML_FROM_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/HyperlinkButton/HyperlinkButton.cpp"
#undef WINUI_XAML_DOCUMENTPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TextBlockAutomationPeer/TextBlockAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockAutomationPeer/RichTextBlockAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RichTextBlockOverflowAutomationPeer/RichTextBlockOverflowAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/HyperlinkButtonAutomationPeer/HyperlinkButtonAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS
}
