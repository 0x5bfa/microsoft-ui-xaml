// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.SliderInteraction.g.h"
#include "runtime/Microsoft.UI.Xaml/InteractionBase/InteractionBase.mux.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    // Public SDK metadata derives this private class from DependencyObject.
    struct SliderInteraction : SliderInteractionT<SliderInteraction, UI::Xaml::implementation::DependencyObject,
        UI::Xaml::IInteractionBase, UI::Xaml::IInteractionBaseOverrides>, UI::Xaml::implementation::InteractionHandlers
    {
        Events GetSupportedEventsCore() override;
        void OnKeyDown(UI::Xaml::UIElement const&, UI::Xaml::Input::KeyRoutedEventArgs const&) override;
        void OnPointerMoved(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        using Notification = UI::Xaml::Data::PropertyChangedEventHandler;
        event_token PropertyChanged(Notification const& handler) { return changes.add(handler); }
        void PropertyChanged(event_token token) noexcept { changes.remove(token); }
        mux::runtime::CollectionEvent<Notification> changes{ tracking };
        UI::Xaml::Controls::Orientation Orientation();
        void Orientation(UI::Xaml::Controls::Orientation const&);
        double Minimum();
        void Minimum(double);
        double Maximum();
        void Maximum(double);
        double Position();
        double SmallChange();
        void SmallChange(double);
        double LargeChange();
        void LargeChange(double);
        void ConfigureTargetElement(UI::Xaml::UIElement const&);
        void UpdatePosition(double);
        void UpdateTransform();
        UI::Xaml::Controls::Orientation m_orientation{ UI::Xaml::Controls::Orientation::Horizontal };
        double m_minimum{}, m_maximum{ 100 }, m_position{}, m_smallChange{ 1 }, m_largeChange{ 10 };
        bool m_hasPointerCapture{};
        winrt::Windows::Foundation::Point m_capturePosition{};
        mux::runtime::tracker_ref<UI::Xaml::Media::TranslateTransform> m_translateTransform{ tracking };
    };
}
