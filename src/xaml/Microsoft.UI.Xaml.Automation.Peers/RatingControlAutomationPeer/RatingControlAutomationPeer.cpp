// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_RATINGCONTROL)
    hstring RatingControlAutomationPeer::GetLocalizedControlTypeCore()
    {
        return bar_resource(L"RatingLocalizedControlType", L"Rating Slider");
    }

    AutomationPeer::Object RatingControlAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
        if (pattern == Pattern::RangeValue) return get_strong().as<Automation::Provider::IRangeValueProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    void RatingControlAutomationPeer::SetValue(hstring const& value)
    {
        formatting::DecimalFormatter formatter;
        if (auto parsed = formatter.ParseDouble(value)) SetValue(parsed.Value());
    }
#else
#include "Automation.Peers.RatingControlAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    RatingControlAutomationPeer::RatingControlAutomationPeer(Controls::RatingControl const& value) { owner = value; }

    RatingControlAutomationPeer::Type RatingControlAutomationPeer::GetAutomationControlTypeCore() { return Type::Slider; }

    bool RatingControlAutomationPeer::IsReadOnly() { return rating().IsReadOnly(); }

    double RatingControlAutomationPeer::Minimum() { return 0; }

    double RatingControlAutomationPeer::Maximum() { return rating().MaxRating(); }

    double RatingControlAutomationPeer::SmallChange() { return 1; }

    double RatingControlAutomationPeer::LargeChange() { return 1; }

    RatingControlAutomationPeer::RatingValue RatingControlAutomationPeer::Value() { return { rating() }; }

    void RatingControlAutomationPeer::SetValue(double value) { rating().Value(value); }

    Controls::RatingControl RatingControlAutomationPeer::rating() { return Owner().as<Controls::RatingControl>(); }
}
#endif
