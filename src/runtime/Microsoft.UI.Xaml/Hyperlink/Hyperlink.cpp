// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Documents/Hyperlink/Hyperlink.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/HyperlinkClickEventArgs/HyperlinkClickEventArgs.mux.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.mux.h"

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
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Link = Documents::implementation::Hyperlink;

    void TextBlock::focus_link(Documents::Hyperlink const& value, Xaml::FocusState state)
    {
        auto old = focusedLink.get();
        focusedLink = value;
        if (old && old != value) get_self<Link>(old)->set_focus(Xaml::FocusState::Unfocused);
        if (value && value == focusedLink.get()) get_self<Link>(value)->set_focus(state);
    }

    void TextBlock::class_PointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId) return;
        auto point = e.GetCurrentPoint(self());
        if (!point.Properties().IsLeftButtonPressed()) return;
        Documents::Hyperlink link{ nullptr };
        auto target = hit_text(point.Position(), &link);
        if (!link && !IsTextSelectionEnabled()) return;
        if (!CapturePointer(e.Pointer())) return;
        pointerId = e.Pointer().PointerId();
        anchor = target.Offset();
        pressedLink = link;
        e.Handled(true);
        if (Focus(Xaml::FocusState::Pointer)) focus_link(link, Xaml::FocusState::Pointer);
        if (!link) Select(target, target);
    }

    void TextBlock::class_PointerMoved(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId != e.Pointer().PointerId() || !IsTextSelectionEnabled() || pressedLink.get()) return;
        e.Handled(true);
        if (auto first = pointer(anchor, Affinity::Forward))
            Select(first, hit_text(e.GetCurrentPoint(self()).Position()));
    }

    void TextBlock::class_PointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId != e.Pointer().PointerId()) return;
        auto link = pressedLink.get();
        class_PointerMoved(e);
        class_PointerCaptureLost(e);
        e.Handled(true);
        if (link)
        {
            Documents::Hyperlink target{ nullptr };
            hit_text(e.GetCurrentPoint(self()).Position(), &target);
            if (target == link) get_self<Link>(link)->invoke();
        }
    }

    void TextBlock::class_PointerCaptureLost(Input::PointerRoutedEventArgs const& e)
    {
        if (pointerId != e.Pointer().PointerId()) return;
        pointerId.reset();
        pressedLink = {};
    }

    void TextBlock::class_KeyDown(Input::KeyRoutedEventArgs const& e)
    {
        using mux::runtime::Key;
        if (auto link = focusedLink.get(); link && e.Key() == Key::Enter)
        {
            e.Handled(true);
            get_self<Link>(link)->invoke();
        }
        else if (IsTextSelectionEnabled() && (GetKeyState(VK_CONTROL) & 0x8000))
        {
            if (e.Key() == Key::A) SelectAll();
            else if (e.Key() == Key::C) CopySelectionToClipboard();
            else return;
            e.Handled(true);
        }
    }
}
