// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RichEditBoxAutomationPeer/RichEditBoxAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include <UIAutomation.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_RICHEDITBOXAUTOMATIONPEER
#include "xaml/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.cpp"
#undef WINUI_XAML_FROM_RICHEDITBOXAUTOMATIONPEER
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using RichPeer = RichEditBoxAutomationPeer;
    using RichControl = Controls::implementation::RichEditBox;
    using TextProvider = Automation::Provider::ITextProvider;
    using TextProvider2 = Automation::Provider::ITextProvider2;
    using EditProvider = Automation::Provider::ITextEditProvider;

    Controls::RichEditBox RichPeer::control()
    {
        auto value = Owner().try_as<Controls::RichEditBox>();
        if (!value) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        return value;
    }

    Peers::TextBoxAutomationPeer RichPeer::view_peer()
    {
        auto view = get_self<RichControl>(control())->editor();
        if (!view) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        auto peer = CreatePeerForElement(view).as<Peers::TextBoxAutomationPeer>();
        peer.EventsSource(get_strong().as<Peer>());
        return peer;
    }

    AutomationPeer::Object RichPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::Text) return get_strong().as<TextProvider>();
        if (kind == Pattern::Text2) return get_strong().as<TextProvider2>();
        if (kind == Pattern::TextEdit) return get_strong().as<EditProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(kind);
    }

    hstring RichPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty() && Owner()) name = mux::runtime::item_text(control().Header());
        return name;
    }

    hstring RichPeer::GetHelpTextCore()
    {
        auto help = FrameworkElementAutomationPeer::GetHelpTextCore();
        if (help.empty() && Owner())
        {
            auto value = control();
            help = mux::runtime::item_text(value.Description());
            if (help.empty()) help = value.PlaceholderText();
        }
        return help;
    }

    bool RichPeer::HasKeyboardFocusCore()
    {
        if (FrameworkElementAutomationPeer::HasKeyboardFocusCore()) return true;
        auto value = Owner().try_as<Controls::RichEditBox>();
        auto view = value ? get_self<RichControl>(value)->editor() : nullptr;
        return view && view.FocusState() != Xaml::FocusState::Unfocused;
    }

    collections::IIterable<AutomationPeer::Peer> RichPeer::GetDescribedByCore()
    {
        auto base = FrameworkElementAutomationPeer::GetDescribedByCore();
        if (!Owner()) return base;
        auto value = control();
        auto rich = get_self<RichControl>(value);
        if (!value.PlaceholderText().empty() && rich->plain_text().empty())
        {
            auto view = rich->editor();
            auto hint = rich->GetTemplateChild(L"PlaceholderTextContentPresenter").try_as<Xaml::UIElement>();
            if (!hint && view)
            {
                view.ApplyTemplate();
                hint = get_self<Controls::implementation::TextBox>(view)->GetTemplateChild(
                    L"PlaceholderTextContentPresenter").try_as<Xaml::UIElement>();
            }
            if (hint)
                if (auto peer = CreatePeerForElement(hint))
                {
                    auto items = single_threaded_vector<Peer>();
                    if (base) for (auto const& item : base) if (item != peer) items.Append(item);
                    items.Append(peer);
                    return items;
                }
        }
        return base;
    }

    RichPeer::Range RichPeer::DocumentRange() { return view_peer().as<TextProvider>().DocumentRange(); }
    com_array<RichPeer::Range> RichPeer::GetSelection() { return view_peer().as<TextProvider>().GetSelection(); }
    com_array<RichPeer::Range> RichPeer::GetVisibleRanges() { return view_peer().as<TextProvider>().GetVisibleRanges(); }
    RichPeer::Range RichPeer::RangeFromPoint(Point const& point) { return view_peer().as<TextProvider>().RangeFromPoint(point); }
    RichPeer::Range RichPeer::RangeFromChild(Provider const& value) { return view_peer().as<TextProvider>().RangeFromChild(value); }
    RichPeer::Range RichPeer::RangeFromAnnotation(Provider const& value) { return view_peer().as<TextProvider2>().RangeFromAnnotation(value); }
    RichPeer::Range RichPeer::GetCaretRange(bool& active) { return view_peer().as<TextProvider2>().GetCaretRange(active); }
    RichPeer::Range RichPeer::GetActiveComposition() { return view_peer().as<EditProvider>().GetActiveComposition(); }
    RichPeer::Range RichPeer::GetConversionTarget() { return view_peer().as<EditProvider>().GetConversionTarget(); }

    RichEditBoxAutomationPeer::RichEditBoxAutomationPeer(Controls::RichEditBox const& value)
    {
        if (!value) throw hresult_invalid_argument();
        owner = value;
    }

    hstring RichEditBoxAutomationPeer::GetClassNameCore() { return L"RichEditBox"; }

    RichEditBoxAutomationPeer::Type RichEditBoxAutomationPeer::GetAutomationControlTypeCore() { return Type::Edit; }

    Automation::SupportedTextSelection RichEditBoxAutomationPeer::SupportedTextSelection() { return Automation::SupportedTextSelection::Single; }
}
