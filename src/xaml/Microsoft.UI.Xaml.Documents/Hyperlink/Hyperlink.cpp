// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Documents/Hyperlink/Hyperlink.h"
#include "xaml/Microsoft.UI.Xaml.Documents/HyperlinkClickEventArgs/HyperlinkClickEventArgs.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    void Hyperlink::invoke()
    {
        auto args = make_self<HyperlinkClickEventArgs>();
        auto link = self().as<Documents::Hyperlink>();
        args->original.set(link);
        raise<winrt::Windows::Foundation::TypedEventHandler<Documents::Hyperlink, Documents::HyperlinkClickEventArgs>>(
            L"Microsoft.UI.Xaml.Documents.Hyperlink.Click", link, args.as<Documents::HyperlinkClickEventArgs>());
        if (auto uri = NavigateUri()) winrt::Windows::System::Launcher::LaunchUriAsync(uri);
    }

    bool Hyperlink::Focus(Xaml::FocusState state)
    {
        auto target = host();
        auto text = target.try_as<Controls::TextBlock>();
        if (auto rich = target.try_as<Controls::RichTextBlock>())
            text = get_self<Controls::implementation::RichTextBlock>(rich)->presenter();
        if (!text || !text.Focus(state)) return false;
        get_self<Controls::implementation::TextBlock>(text)->focus_link(self().as<Documents::Hyperlink>(), state);
        return true;
    }

    void Hyperlink::set_focus(Xaml::FocusState state)
    {
        auto previous = FocusState();
        if (state == previous) return;
        update(FocusStateDescriptor, Source::Inherited, box_value(state));
        if (previous != Xaml::FocusState::Unfocused && state != Xaml::FocusState::Unfocused) return;
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(state == Xaml::FocusState::Unfocused ?
            L"Microsoft.UI.Xaml.Documents.Hyperlink.LostFocus" : L"Microsoft.UI.Xaml.Documents.Hyperlink.GotFocus",
            self(), args.as<Xaml::RoutedEventArgs>());
    }

    Documents::UnderlineStyle Hyperlink::DefaultUnderlineStyle() { return Documents::UnderlineStyle::Single; }

    bool Hyperlink::DefaultIsTabStop() { return true; }

    Media::Brush Hyperlink::DefaultForeground() { return Media::SolidColorBrush({ 255, 0, 103, 192 }); }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Link = Documents::implementation::Hyperlink;

#define WINUI_XAML_FROM_HYPERLINK
#include "xaml/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.cpp"
#undef WINUI_XAML_FROM_HYPERLINK
}
