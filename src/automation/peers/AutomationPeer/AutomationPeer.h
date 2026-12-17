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

        Object GetPattern(Peers::PatternInterface const& patternInterface);
        hstring GetAcceleratorKey();
        hstring GetAccessKey();
        Peers::AutomationControlType GetAutomationControlType();
        hstring GetAutomationId();
        Rect GetBoundingRectangle();
        collections::IVector<Peer> GetChildren();
        Object Navigate(Peers::AutomationNavigationDirection const& direction);
        hstring GetClassName();
        Point GetClickablePoint();
        hstring GetHelpText();
        hstring GetItemStatus();
        hstring GetItemType();
        Peer GetLabeledBy();
        hstring GetLocalizedControlType();
        hstring GetName();
        Peers::AutomationOrientation GetOrientation();
        bool HasKeyboardFocus();
        bool IsContentElement();
        bool IsControlElement();
        bool IsEnabled();
        bool IsKeyboardFocusable();
        bool IsOffscreen();
        bool IsPassword();
        bool IsRequiredForForm();
        void SetFocus();
        Peer GetPeerFromPoint(Point const& point);
        Object GetElementFromPoint(Point const& pointInWindowCoordinates);
        Object GetFocusedElement();
        Peers::AutomationLiveSetting GetLiveSetting();
        collections::IVectorView<Peer> GetControlledPeers();
        collections::IVector<Peers::AutomationPeerAnnotation> GetAnnotations();
        std::int32_t GetPositionInSet();
        std::int32_t GetSizeOfSet();
        std::int32_t GetLevel();
        Peers::AutomationLandmarkType GetLandmarkType();
        hstring GetLocalizedLandmarkType();
        bool IsPeripheral();
        bool IsDataValidForForm();
        hstring GetFullDescription();
        std::int32_t GetCulture();
        Peers::AutomationHeadingLevel GetHeadingLevel();
        bool IsDialog();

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
        void ShowContextMenu();
        virtual void ShowContextMenuCore();
        Peer GetParent();
        void SetParent(Peer const&);
        Peer EventsSource();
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
