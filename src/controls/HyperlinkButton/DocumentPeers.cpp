// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include <winrt/Windows.System.h>
#include "controls/TextBlock/TextBlock.h"
#include "controls/TextBlock/TextBlockAutomationPeer/TextBlockAutomationPeer.h"
#include "controls/RichTextBlock/RichTextBlock.h"
#include "controls/RichTextBlock/RichTextBlockAutomationPeer/RichTextBlockAutomationPeer.h"
#include "controls/RichTextBlock/RichTextBlockOverflow.h"
#include "controls/RichTextBlock/RichTextBlockOverflowAutomationPeer/RichTextBlockOverflowAutomationPeer.h"
#include "controls/Image/Image.h"
#include "controls/Image/ImageAutomationPeer/ImageAutomationPeer.h"
#include "controls/HyperlinkButton/HyperlinkButton.h"
#include "controls/HyperlinkButton/HyperlinkButtonAutomationPeer/HyperlinkButtonAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_DOCUMENTPEERS
#include "controls/TextBlock/TextBlock.cpp"
#undef WINUI_XAML_FROM_DOCUMENTPEERS

#define WINUI_XAML_FROM_DOCUMENTPEERS
#include "controls/RichTextBlock/RichTextBlock.cpp"
#undef WINUI_XAML_FROM_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "controls/RichTextBlock/RichTextBlockOverflow.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_FROM_DOCUMENTPEERS
#include "controls/Image/Image.cpp"
#undef WINUI_XAML_FROM_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "controls/HyperlinkButton/HyperlinkButton.cpp"
#undef WINUI_XAML_DOCUMENTPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_DOCUMENTPEERS
#include "controls/TextBlock/TextBlockAutomationPeer/TextBlockAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "controls/RichTextBlock/RichTextBlockAutomationPeer/RichTextBlockAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "controls/RichTextBlock/RichTextBlockOverflowAutomationPeer/RichTextBlockOverflowAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS

#define WINUI_XAML_DOCUMENTPEERS
#include "controls/HyperlinkButton/HyperlinkButtonAutomationPeer/HyperlinkButtonAutomationPeer.cpp"
#undef WINUI_XAML_DOCUMENTPEERS
}
