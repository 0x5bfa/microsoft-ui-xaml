// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    namespace collections = winrt::Windows::Foundation::Collections;

    struct AutomationPeer : generated::AutomationPeerT<AutomationPeer>
    {
        using Peer = Peers::AutomationPeer;
        using Pattern = Peers::PatternInterface;
        using Type = Peers::AutomationControlType;
        using Rect = winrt::Windows::Foundation::Rect;
        using Point = winrt::Windows::Foundation::Point;
        using Provider = Automation::Provider::IRawElementProviderSimple;

        Object GetPattern(Peers::PatternInterface const& patternInterface) { return overridable().GetPatternCore(patternInterface); }
        hstring GetAcceleratorKey() { return overridable().GetAcceleratorKeyCore(); }
        hstring GetAccessKey() { return overridable().GetAccessKeyCore(); }
        Peers::AutomationControlType GetAutomationControlType() { return overridable().GetAutomationControlTypeCore(); }
        hstring GetAutomationId() { return overridable().GetAutomationIdCore(); }
        Rect GetBoundingRectangle() { return overridable().GetBoundingRectangleCore(); }
        collections::IVector<Peer> GetChildren() { return overridable().GetChildrenCore(); }
        Object Navigate(Peers::AutomationNavigationDirection const& direction) { return overridable().NavigateCore(direction); }
        hstring GetClassName() { return overridable().GetClassNameCore(); }
        Point GetClickablePoint() { return overridable().GetClickablePointCore(); }
        hstring GetHelpText() { return overridable().GetHelpTextCore(); }
        hstring GetItemStatus() { return overridable().GetItemStatusCore(); }
        hstring GetItemType() { return overridable().GetItemTypeCore(); }
        Peer GetLabeledBy() { return overridable().GetLabeledByCore(); }
        hstring GetLocalizedControlType() { return overridable().GetLocalizedControlTypeCore(); }
        hstring GetName() { return overridable().GetNameCore(); }
        Peers::AutomationOrientation GetOrientation() { return overridable().GetOrientationCore(); }
        bool HasKeyboardFocus() { return overridable().HasKeyboardFocusCore(); }
        bool IsContentElement() { return overridable().IsContentElementCore(); }
        bool IsControlElement() { return overridable().IsControlElementCore(); }
        bool IsEnabled() { return overridable().IsEnabledCore(); }
        bool IsKeyboardFocusable() { return overridable().IsKeyboardFocusableCore(); }
        bool IsOffscreen() { return overridable().IsOffscreenCore(); }
        bool IsPassword() { return overridable().IsPasswordCore(); }
        bool IsRequiredForForm() { return overridable().IsRequiredForFormCore(); }
        void SetFocus() { overridable().SetFocusCore(); }
        Peer GetPeerFromPoint(Point const& point) { return overridable().GetPeerFromPointCore(point); }
        Object GetElementFromPoint(Point const& pointInWindowCoordinates) { return overridable().GetElementFromPointCore(pointInWindowCoordinates); }
        Object GetFocusedElement() { return overridable().GetFocusedElementCore(); }
        Peers::AutomationLiveSetting GetLiveSetting() { return overridable().GetLiveSettingCore(); }
        collections::IVectorView<Peer> GetControlledPeers() { return overridable().GetControlledPeersCore(); }
        collections::IVector<Peers::AutomationPeerAnnotation> GetAnnotations() { return overridable().GetAnnotationsCore(); }
        std::int32_t GetPositionInSet() { return overridable().GetPositionInSetCore(); }
        std::int32_t GetSizeOfSet() { return overridable().GetSizeOfSetCore(); }
        std::int32_t GetLevel() { return overridable().GetLevelCore(); }
        Peers::AutomationLandmarkType GetLandmarkType() { return overridable().GetLandmarkTypeCore(); }
        hstring GetLocalizedLandmarkType() { return overridable().GetLocalizedLandmarkTypeCore(); }
        bool IsPeripheral() { return overridable().IsPeripheralCore(); }
        bool IsDataValidForForm() { return overridable().IsDataValidForFormCore(); }
        hstring GetFullDescription() { return overridable().GetFullDescriptionCore(); }
        std::int32_t GetCulture() { return overridable().GetCultureCore(); }
        Peers::AutomationHeadingLevel GetHeadingLevel() { return overridable().GetHeadingLevelCore(); }
        bool IsDialog() { return overridable().IsDialogCore(); }

        virtual Object GetPatternCore(Peers::PatternInterface const& patternInterface);
        virtual hstring GetAcceleratorKeyCore();
        static hstring accelerator_key_override(hstring const& text);
        virtual hstring GetAccessKeyCore();
        virtual Peers::AutomationControlType GetAutomationControlTypeCore();
        virtual hstring GetAutomationIdCore();
        virtual Rect GetBoundingRectangleCore();
        virtual collections::IVector<Peer> GetChildrenCore();
        virtual Object NavigateCore(Peers::AutomationNavigationDirection const& direction);
        virtual hstring GetClassNameCore();
        virtual Point GetClickablePointCore();
        virtual hstring GetHelpTextCore();
        virtual hstring GetItemStatusCore();
        virtual hstring GetItemTypeCore();
        virtual Peer GetLabeledByCore();
        virtual hstring GetLocalizedControlTypeCore();
        virtual hstring GetNameCore();
        virtual Peers::AutomationOrientation GetOrientationCore();
        virtual bool HasKeyboardFocusCore();
        virtual bool IsContentElementCore();
        virtual bool IsControlElementCore();
        virtual bool IsEnabledCore();
        virtual bool IsKeyboardFocusableCore();
        virtual bool IsOffscreenCore();
        virtual bool IsPasswordCore();
        virtual bool IsRequiredForFormCore();
        virtual void SetFocusCore();
        virtual Peer GetPeerFromPointCore(Point const& point);
        virtual Object GetElementFromPointCore(Point const& pointInWindowCoordinates);
        virtual Object GetFocusedElementCore();
        virtual Peers::AutomationLiveSetting GetLiveSettingCore();
        virtual collections::IVectorView<Peer> GetControlledPeersCore();
        virtual collections::IVector<Peers::AutomationPeerAnnotation> GetAnnotationsCore();
        virtual std::int32_t GetPositionInSetCore();
        virtual std::int32_t GetSizeOfSetCore();
        virtual std::int32_t GetLevelCore();
        virtual Peers::AutomationLandmarkType GetLandmarkTypeCore();
        virtual hstring GetLocalizedLandmarkTypeCore();
        virtual bool IsPeripheralCore();
        virtual bool IsDataValidForFormCore();
        virtual hstring GetFullDescriptionCore();
        virtual collections::IIterable<Peer> GetDescribedByCore();
        virtual collections::IIterable<Peer> GetFlowsToCore();
        virtual collections::IIterable<Peer> GetFlowsFromCore();
        virtual std::int32_t GetCultureCore();
        virtual Peers::AutomationHeadingLevel GetHeadingLevelCore();
        virtual bool IsDialogCore();

        static bool ListenerExists(AutomationEvents const& eventId);
        void RaiseAutomationEvent(AutomationEvents const& eventId);
        void RaisePropertyChangedEvent(Automation::AutomationProperty const&, Object const&, Object const&);
        void RaiseTextEditTextChangedEvent(Automation::AutomationTextEditChangeType const&, collections::IVectorView<hstring> const&);
        void RaiseStructureChangedEvent(AutomationStructureChangeType const&, Peer const& child);
        void RaiseNotificationEvent(AutomationNotificationKind const&, AutomationNotificationProcessing const&, hstring const&, hstring const&);
        void InvalidatePeer();
        void ShowContextMenu() { overridable().ShowContextMenuCore(); }
        virtual void ShowContextMenuCore();
        Peer GetParent();
        void SetParent(Peer const&);
        Peer EventsSource() { return eventSource.get(); }
        void EventsSource(Peer const& value);
        Peer PeerFromProvider(Provider const&);
        Provider ProviderFromPeer(Peer const&);
        static Peers::RawElementProviderRuntimeId GenerateRawElementProviderRuntimeId();

        weak_ref<Xaml::UIElement> owner;
        weak_ref<Peer> explicitParent;
        weak_ref<Peer> eventSource;
        weak_ref<Provider> provider;
        Peers::RawElementProviderRuntimeId id = GenerateRawElementProviderRuntimeId();
    };
}
