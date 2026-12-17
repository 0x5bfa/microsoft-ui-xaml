// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_AUTOSUGGESTBOX)
    void AutoSuggestBoxAutomationPeer::Invoke()
    {
        auto control = Owner().try_as<Controls::AutoSuggestBox>();
        if (!control || !control.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        get_self<Controls::implementation::AutoSuggestBox>(control)->submit(nullptr);
    }

    collections::IVectorView<AutomationPeer::Peer> AutoSuggestBoxAutomationPeer::GetControlledPeersCore()
    {
        auto control = Owner().try_as<Controls::AutoSuggestBox>();
        if (control && control.IsSuggestionListOpen())
        {
            auto target = get_self<Controls::implementation::AutoSuggestBox>(control)->suggestions();
            if (target)
            {
                auto result = single_threaded_vector<Peer>();
                if (auto related = CreatePeerForElement(target)) result.Append(related);
                return result.GetView();
            }
        }
        return FrameworkElementAutomationPeer::GetControlledPeersCore();
    }
#else
#include "Automation.Peers.AutoSuggestBoxAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AutoSuggestBoxAutomationPeer::AutoSuggestBoxAutomationPeer(Controls::AutoSuggestBox const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    AutoSuggestBoxAutomationPeer::Type AutoSuggestBoxAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }

    hstring AutoSuggestBoxAutomationPeer::GetClassNameCore() { return L"AutoSuggestBox"; }

    AutoSuggestBoxAutomationPeer::Object AutoSuggestBoxAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::Invoke) return get_strong().as<Automation::Provider::IInvokeProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
}
#endif
