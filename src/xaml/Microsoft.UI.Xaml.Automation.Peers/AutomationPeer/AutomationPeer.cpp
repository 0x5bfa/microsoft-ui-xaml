// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_AUTOMATION)
    AutomationPeer::Rect AutomationPeer::GetBoundingRectangleCore()
    {
        auto value = owner.get();
        return value ? Node::node(value).absolute() : Rect{};
    }

    bool AutomationPeer::IsEnabledCore() { auto value = owner.get(); return value && Node::node(value).enabled(); }
    bool AutomationPeer::HasKeyboardFocusCore()
    {
        auto value = owner.get();
        return value && value.FocusState() != Xaml::FocusState::Unfocused;
    }

    hstring AutomationPeer::GetClassNameCore()
    {
        if (auto value = owner.get())
        {
            auto name = get_class_name(value);
            return hstring(std::wstring_view(name).substr(std::wstring_view(name).find_last_of(L'.') + 1));
        }
        return {};
    }

    hstring AutomationPeer::GetNameCore()
    {
        auto value = owner.get();
        if (!value) return {};
        if (auto name = AP::GetName(value); !name.empty()) return name;
        if (auto label = AP::GetLabeledBy(value); label && label != value)
        {
            if (auto name = AP::GetName(label); !name.empty()) return name;
            if (auto control = label.try_as<Controls::ContentControl>())
                if (auto text = control.Content().try_as<hstring>()) return *text;
        }
        if (auto control = value.try_as<Controls::ContentControl>())
            if (auto text = control.Content().try_as<hstring>()) return *text;
        if (auto fe = value.try_as<Xaml::FrameworkElement>()) return fe.Name();
        return {};
    }

    void AutomationPeer::SetFocusCore()
    {
        if (auto value = owner.get()) value.Focus(Xaml::FocusState::Programmatic);
    }

    AutomationPeer::Object AutomationPeer::GetPatternCore(Peers::PatternInterface const& patternInterface)
    {
        return nullptr;
    }

    hstring AutomationPeer::GetAcceleratorKeyCore()
    {
        auto value = owner.get();
        return value ? AP::GetAcceleratorKey(value) : hstring{};
    }

    hstring AutomationPeer::accelerator_key_override(hstring const& text)
    {
        // An override containing only spaces hides the shortcut. Preserve
        // leading spaces in other overrides, as the original UIA peer did.
        std::wstring_view value(text);
        auto end = value.find_last_not_of(L' ');
        return end == value.npos ? hstring{} : hstring(value.substr(0, end + 1));
    }

    hstring AutomationPeer::GetAccessKeyCore()
    {
        auto value = owner.get();
        return value ? AP::GetAccessKey(value) : hstring{};
    }

    Peers::AutomationControlType AutomationPeer::GetAutomationControlTypeCore()
    {
        auto value = owner.get();
        return value ? AP::GetAutomationControlType(value) : Type::Custom;
    }

    hstring AutomationPeer::GetAutomationIdCore()
    {
        auto value = owner.get();
        return value ? AP::GetAutomationId(value) : hstring{};
    }

    collections::IVector<Peer> AutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        if (auto value = owner.get()) append_children(value, result);
        return result;
    }

    AutomationPeer::Object AutomationPeer::NavigateCore(Peers::AutomationNavigationDirection const& direction)
    {
        if (direction == Direction::Parent) return GetParent();
        if (direction == Direction::FirstChild || direction == Direction::LastChild)
        {
            auto list = GetChildren();
            return list && list.Size() ? list.GetAt(direction == Direction::FirstChild ? 0 : list.Size() - 1) : nullptr;
        }
        auto parent = GetParent();
        if (!parent) return nullptr;
        auto siblings = parent.GetChildren();
        uint32_t index{};
        if (!siblings || !siblings.IndexOf(get_strong().as<Peer>(), index)) return nullptr;
        if (direction == Direction::NextSibling && index + 1 < siblings.Size()) return siblings.GetAt(index + 1);
        if (direction == Direction::PreviousSibling && index) return siblings.GetAt(index - 1);
        return nullptr;
    }

    Point AutomationPeer::GetClickablePointCore()
    {
        auto bounds = GetBoundingRectangle();
        if (IsOffscreen()) return { NAN, NAN };
        return { bounds.X + bounds.Width / 2, bounds.Y + bounds.Height / 2 };
    }

    hstring AutomationPeer::GetHelpTextCore()
    {
        auto value = owner.get();
        return value ? AP::GetHelpText(value) : hstring{};
    }

    hstring AutomationPeer::GetItemStatusCore()
    {
        auto value = owner.get();
        return value ? AP::GetItemStatus(value) : hstring{};
    }

    hstring AutomationPeer::GetItemTypeCore()
    {
        auto value = owner.get();
        return value ? AP::GetItemType(value) : hstring{};
    }

    Peer AutomationPeer::GetLabeledByCore()
    {
        auto value = owner.get();
        auto label = value ? AP::GetLabeledBy(value) : nullptr;
        return label ? FrameworkElementAutomationPeer::CreatePeerForElement(label) : nullptr;
    }

    hstring AutomationPeer::GetLocalizedControlTypeCore()
    {
        if (auto value = owner.get())
        {
            auto label = AP::GetLocalizedControlType(value);
            if (!label.empty()) return label;
        }

        // Ask the overridable peer for its actual type before selecting the default label.
        using mux::runtime::localized_string;
        switch (GetAutomationControlType())
        {
        case Type::Button: return localized_string(5200, L"button");
        case Type::Calendar: return localized_string(5201, L"calendar");
        case Type::CheckBox: return localized_string(5202, L"check box");
        case Type::ComboBox: return localized_string(5203, L"combo box");
        case Type::Edit: return localized_string(5204, L"edit");
        case Type::Hyperlink: return localized_string(5205, L"link");
        case Type::Image: return localized_string(5206, L"image");
        case Type::ListItem: return localized_string(5207, L"list item");
        case Type::List: return localized_string(5208, L"list");
        case Type::Menu: return localized_string(5209, L"menu");
        case Type::MenuBar: return localized_string(5210, L"menu bar");
        case Type::MenuItem: return localized_string(5211, L"menu item");
        case Type::ProgressBar: return localized_string(5212, L"progress bar");
        case Type::RadioButton: return localized_string(5213, L"radio button");
        case Type::ScrollBar: return localized_string(5214, L"scroll bar");
        case Type::Slider: return localized_string(5215, L"slider");
        case Type::Spinner: return localized_string(5216, L"spinner");
        case Type::StatusBar: return localized_string(5217, L"status bar");
        case Type::Tab: return localized_string(5218, L"tab");
        case Type::TabItem: return localized_string(5219, L"tab item");
        case Type::Text: return localized_string(5220, L"text");
        case Type::ToolBar: return localized_string(5221, L"tool bar");
        case Type::ToolTip: return localized_string(5222, L"tool tip");
        case Type::Tree: return localized_string(5223, L"tree");
        case Type::TreeItem: return localized_string(5224, L"tree item");
        case Type::Custom: return localized_string(5225, L"custom");
        case Type::Group: return localized_string(5226, L"group");
        case Type::Thumb: return localized_string(5227, L"thumb");
        case Type::DataGrid: return localized_string(5228, L"data grid");
        case Type::DataItem: return localized_string(5229, L"data item");
        case Type::Document: return localized_string(5230, L"document");
        case Type::SplitButton: return localized_string(5231, L"split button");
        case Type::Window: return localized_string(5232, L"window");
        case Type::Pane: return localized_string(5233, L"pane");
        case Type::Header: return localized_string(5234, L"header");
        case Type::HeaderItem: return localized_string(5235, L"header item");
        case Type::Table: return localized_string(5236, L"table");
        case Type::TitleBar: return localized_string(5237, L"title bar");
        case Type::Separator: return localized_string(5238, L"separator");
        case Type::SemanticZoom: return localized_string(5239, L"semantic zoom");
        case Type::AppBar: return localized_string(5280, L"app bar");
        case Type::FlipView: return localized_string(5343, L"flip view");
        default: throw hresult_error(E_FAIL);
        }
    }

    Peers::AutomationOrientation AutomationPeer::GetOrientationCore()
    {
        return Peers::AutomationOrientation::None;
    }

    bool AutomationPeer::IsContentElementCore()
    {
        auto value = owner.get();
        return value && AP::GetAccessibilityView(value) == AccessibilityView::Content;
    }

    bool AutomationPeer::IsControlElementCore()
    {
        auto value = owner.get();
        return value && AP::GetAccessibilityView(value) != AccessibilityView::Raw;
    }

    bool AutomationPeer::IsKeyboardFocusableCore()
    {
        auto value = owner.get();
        return value && value.IsTabStop() && IsEnabled() && value.Visibility() == Xaml::Visibility::Visible;
    }

    bool AutomationPeer::IsOffscreenCore()
    {
        auto value = owner.get();
        if (!value || !value.XamlRoot() || !value.XamlRoot().IsHostVisible()) return true;
        for (auto current = value; current; current = Node::node(current).visual_parent())
            if (current.Visibility() == Xaml::Visibility::Collapsed) return true;
        auto bounds = GetBoundingRectangle();
        auto size = value.XamlRoot().Size();
        return bounds.Width <= 0 || bounds.Height <= 0 || bounds.X >= size.Width || bounds.Y >= size.Height ||
            bounds.X + bounds.Width <= 0 || bounds.Y + bounds.Height <= 0;
    }

    bool AutomationPeer::IsPasswordCore()
    {
        return false;
    }

    bool AutomationPeer::IsRequiredForFormCore()
    {
        auto value = owner.get();
        return value ? AP::GetIsRequiredForForm(value) : bool{};
    }

    Peer AutomationPeer::GetPeerFromPointCore(Point const& point)
    {
        auto value = owner.get();
        return value ? nearest(Node::node(value).hit(point.X, point.Y)) : nullptr;
    }

    AutomationPeer::Object AutomationPeer::GetElementFromPointCore(Point const& pointInWindowCoordinates)
    {
        return GetPeerFromPoint(pointInWindowCoordinates);
    }

    AutomationPeer::Object AutomationPeer::GetFocusedElementCore()
    {
        auto value = owner.get();
        auto host = value ? Node::node(value).host() : nullptr;
        return host ? nearest(host->focused.get()) : nullptr;
    }

    Peers::AutomationLiveSetting AutomationPeer::GetLiveSettingCore()
    {
        auto value = owner.get();
        return value ? AP::GetLiveSetting(value) : Peers::AutomationLiveSetting{};
    }

    collections::IVectorView<Peer> AutomationPeer::GetControlledPeersCore()
    {
        auto peers = single_threaded_vector<Peer>();
        if (auto value = owner.get())
            for (auto const& target : AP::GetControlledPeers(value))
                if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(target)) peers.Append(peer);
        return peers.GetView();
    }

    collections::IVector<Peers::AutomationPeerAnnotation> AutomationPeer::GetAnnotationsCore()
    {
        auto annotations = single_threaded_vector<Peers::AutomationPeerAnnotation>();
        if (auto value = owner.get())
        {
            for (auto const& item : AP::GetAnnotations(value))
            {
                auto element = item.Element();
                auto peer = element ? FrameworkElementAutomationPeer::CreatePeerForElement(element) : nullptr;
                annotations.Append(make<AutomationPeerAnnotation>(item.Type(), peer));
            }
        }
        return annotations;
    }

    std::int32_t AutomationPeer::GetPositionInSetCore()
    {
        auto value = owner.get();
        return value ? AP::GetPositionInSet(value) : std::int32_t{};
    }

    std::int32_t AutomationPeer::GetSizeOfSetCore()
    {
        auto value = owner.get();
        return value ? AP::GetSizeOfSet(value) : std::int32_t{};
    }

    std::int32_t AutomationPeer::GetLevelCore()
    {
        auto value = owner.get();
        return value ? AP::GetLevel(value) : std::int32_t{};
    }

    Peers::AutomationLandmarkType AutomationPeer::GetLandmarkTypeCore()
    {
        auto value = owner.get();
        return value ? AP::GetLandmarkType(value) : Peers::AutomationLandmarkType{};
    }

    hstring AutomationPeer::GetLocalizedLandmarkTypeCore()
    {
        auto value = owner.get();
        return value ? AP::GetLocalizedLandmarkType(value) : hstring{};
    }

    bool AutomationPeer::IsPeripheralCore()
    {
        auto value = owner.get();
        return value ? AP::GetIsPeripheral(value) : bool{};
    }

    bool AutomationPeer::IsDataValidForFormCore()
    {
        auto value = owner.get();
        return value ? AP::GetIsDataValidForForm(value) : bool{};
    }

    hstring AutomationPeer::GetFullDescriptionCore()
    {
        auto value = owner.get();
        return value ? AP::GetFullDescription(value) : hstring{};
    }

    collections::IIterable<Peer> AutomationPeer::GetDescribedByCore()
    {
        auto value = owner.get();
        return value ? related(AP::GetDescribedBy(value)) : nullptr;
    }

    collections::IIterable<Peer> AutomationPeer::GetFlowsToCore()
    {
        auto value = owner.get();
        return value ? related(AP::GetFlowsTo(value)) : nullptr;
    }

    collections::IIterable<Peer> AutomationPeer::GetFlowsFromCore()
    {
        auto value = owner.get();
        return value ? related(AP::GetFlowsFrom(value)) : nullptr;
    }

    std::int32_t AutomationPeer::GetCultureCore()
    {
        auto value = owner.get();
        return value ? AP::GetCulture(value) : std::int32_t{};
    }

    Peers::AutomationHeadingLevel AutomationPeer::GetHeadingLevelCore()
    {
        auto value = owner.get();
        return value ? AP::GetHeadingLevel(value) : Peers::AutomationHeadingLevel{};
    }

    bool AutomationPeer::IsDialogCore()
    {
        auto value = owner.get();
        return value ? AP::GetIsDialog(value) : bool{};
    }

    Peer AutomationPeer::GetParent()
    {
        if (auto parent = explicitParent.get()) return parent;
        auto value = owner.get();
        return value ? nearest(Node::node(value).visual_parent()) : nullptr;
    }

    void AutomationPeer::SetParent(Peer const& value)
    {
        auto self = get_strong().as<Peer>();
        for (auto current = value; current; current = current.GetParent())
            if (current == self) throw hresult_invalid_argument();
        explicitParent = value;
    }

    void AutomationPeer::EventsSource(Peer const& value)
    {
        auto self = get_strong().as<Peer>();
        for (auto current = value; current; current = current.EventsSource())
            if (current == self) throw hresult_invalid_argument();
        eventSource = value;
    }

    Peer AutomationPeer::PeerFromProvider(Provider const& value)
    {
        if (!value) return nullptr;
        return get_self<Automation::Provider::implementation::IRawElementProviderSimple>(value)->peer.get();
    }

    AutomationPeer::Provider AutomationPeer::ProviderFromPeer(Peer const& value)
    {
        if (!value) return nullptr;
        auto peer = get_self<AutomationPeer>(value);
        if (auto cached = peer->provider.get()) return cached;
        auto result = make<Automation::Provider::implementation::IRawElementProviderSimple>(value);
        peer->provider = result;
        return result;
    }

    RawElementProviderRuntimeId AutomationPeer::GenerateRawElementProviderRuntimeId()
    {
        static std::atomic<uint32_t> sequence{};
        return { GetCurrentProcessId(), ++sequence };
    }
#elif defined(WINUI_XAML_PROVIDER)
    bool AutomationPeer::ListenerExists(AutomationEvents const& event)
    {
        return automation_event(event) && UiaClientsAreListening();
    }

    void AutomationPeer::RaiseAutomationEvent(AutomationEvents const& event)
    {
        if (auto provider = event_provider(get_strong().as<Peer>()))
            check_hresult(UiaRaiseAutomationEvent(provider.get(), automation_event(event)));
    }

    void AutomationPeer::InvalidatePeer()
    {
        RaiseAutomationEvent(AutomationEvents::LayoutInvalidated);
    }

    void AutomationPeer::RaisePropertyChangedEvent(Automation::AutomationProperty const& property,
        Object const& oldValue, Object const& newValue)
    {
        if (!property) throw hresult_invalid_argument();
        std::shared_ptr<AutomationConnection> live;
        if (auto provider = event_provider(get_strong().as<Peer>(), &live))
        {
            Variant before, after;
            event_value(*live, before, oldValue);
            event_value(*live, after, newValue);
            auto id = get_self<Automation::implementation::AutomationProperty>(property)->id;
            check_hresult(UiaRaiseAutomationPropertyChangedEvent(provider.get(), id, before, after));
        }
    }

    void AutomationPeer::RaiseStructureChangedEvent(AutomationStructureChangeType const& change, Peer const& child)
    {
        if (uint32_t(change) > uint32_t(AutomationStructureChangeType::ChildrenReordered))
            throw hresult_error(E_UNEXPECTED);
        auto removed = change == AutomationStructureChangeType::ChildRemoved;
        if (removed && !child) throw hresult_error(E_POINTER);

        auto provider = event_provider(get_strong().as<Peer>());
        if (!provider) return;
        auto type = ::StructureChangeType(change);
        if (removed)
        {
            int ids[]{ UiaAppendRuntimeId, runtime_id(child) };
            check_hresult(UiaRaiseStructureChangedEvent(provider.get(), type, ids, static_cast<int>(std::size(ids))));
        }
        else check_hresult(UiaRaiseStructureChangedEvent(provider.get(), type, nullptr, 0));
    }

    void AutomationPeer::RaiseTextEditTextChangedEvent(Automation::AutomationTextEditChangeType const& change,
        collections::IVectorView<hstring> const& data)
    {
        if (auto provider = event_provider(get_strong().as<Peer>()))
        {
            Array values(VT_BSTR, data.Size());
            LONG i{};
            for (auto const& text : data)
            {
                Variant value;
                value.set(text);
                values.put(i++, value.bstrVal);
            }
            check_hresult(UiaRaiseTextEditTextChangedEvent(provider.get(), ::TextEditChangeType(change), values.value));
        }
    }

    void AutomationPeer::RaiseNotificationEvent(AutomationNotificationKind const& kind,
        AutomationNotificationProcessing const& processing, hstring const& display, hstring const& activity)
    {
        if (auto provider = event_provider(get_strong().as<Peer>()))
        {
            Variant text, id;
            text.set(display);
            id.set(activity);
            check_hresult(UiaRaiseNotificationEvent(provider.get(), ::NotificationKind(kind),
                ::NotificationProcessing(processing), text.bstrVal, id.bstrVal));
        }
    }

    void AutomationPeer::ShowContextMenuCore()
    {
        auto value = owner.get();
        if (!value) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        if (auto flyout = value.ContextFlyout()) flyout.ShowAt(value.as<Xaml::FrameworkElement>());
        else if (auto host = Node::node(value).host(); host && host->window)
        {
            auto hwnd = host->window;
            PostMessageW(hwnd, WM_CONTEXTMENU, reinterpret_cast<WPARAM>(hwnd), LPARAM(-1));
        }
    }
#else
#include "Automation.Peers.AutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AutomationPeer::Object AutomationPeer::GetPattern(Peers::PatternInterface const& patternInterface) { return overridable().GetPatternCore(patternInterface); }

    hstring AutomationPeer::GetAcceleratorKey() { return overridable().GetAcceleratorKeyCore(); }

    hstring AutomationPeer::GetAccessKey() { return overridable().GetAccessKeyCore(); }

    Peers::AutomationControlType AutomationPeer::GetAutomationControlType() { return overridable().GetAutomationControlTypeCore(); }

    hstring AutomationPeer::GetAutomationId() { return overridable().GetAutomationIdCore(); }

    AutomationPeer::Rect AutomationPeer::GetBoundingRectangle() { return overridable().GetBoundingRectangleCore(); }

    collections::IVector<AutomationPeer::Peer> AutomationPeer::GetChildren() { return overridable().GetChildrenCore(); }

    AutomationPeer::Object AutomationPeer::Navigate(Peers::AutomationNavigationDirection const& direction) { return overridable().NavigateCore(direction); }

    hstring AutomationPeer::GetClassName() { return overridable().GetClassNameCore(); }

    AutomationPeer::Point AutomationPeer::GetClickablePoint() { return overridable().GetClickablePointCore(); }

    hstring AutomationPeer::GetHelpText() { return overridable().GetHelpTextCore(); }

    hstring AutomationPeer::GetItemStatus() { return overridable().GetItemStatusCore(); }

    hstring AutomationPeer::GetItemType() { return overridable().GetItemTypeCore(); }

    AutomationPeer::Peer AutomationPeer::GetLabeledBy() { return overridable().GetLabeledByCore(); }

    hstring AutomationPeer::GetLocalizedControlType() { return overridable().GetLocalizedControlTypeCore(); }

    hstring AutomationPeer::GetName() { return overridable().GetNameCore(); }

    Peers::AutomationOrientation AutomationPeer::GetOrientation() { return overridable().GetOrientationCore(); }

    bool AutomationPeer::HasKeyboardFocus() { return overridable().HasKeyboardFocusCore(); }

    bool AutomationPeer::IsContentElement() { return overridable().IsContentElementCore(); }

    bool AutomationPeer::IsControlElement() { return overridable().IsControlElementCore(); }

    bool AutomationPeer::IsEnabled() { return overridable().IsEnabledCore(); }

    bool AutomationPeer::IsKeyboardFocusable() { return overridable().IsKeyboardFocusableCore(); }

    bool AutomationPeer::IsOffscreen() { return overridable().IsOffscreenCore(); }

    bool AutomationPeer::IsPassword() { return overridable().IsPasswordCore(); }

    bool AutomationPeer::IsRequiredForForm() { return overridable().IsRequiredForFormCore(); }

    void AutomationPeer::SetFocus() { overridable().SetFocusCore(); }

    AutomationPeer::Peer AutomationPeer::GetPeerFromPoint(Point const& point) { return overridable().GetPeerFromPointCore(point); }

    AutomationPeer::Object AutomationPeer::GetElementFromPoint(Point const& pointInWindowCoordinates) { return overridable().GetElementFromPointCore(pointInWindowCoordinates); }

    AutomationPeer::Object AutomationPeer::GetFocusedElement() { return overridable().GetFocusedElementCore(); }

    Peers::AutomationLiveSetting AutomationPeer::GetLiveSetting() { return overridable().GetLiveSettingCore(); }

    collections::IVectorView<AutomationPeer::Peer> AutomationPeer::GetControlledPeers() { return overridable().GetControlledPeersCore(); }

    collections::IVector<Peers::AutomationPeerAnnotation> AutomationPeer::GetAnnotations() { return overridable().GetAnnotationsCore(); }

    std::int32_t AutomationPeer::GetPositionInSet() { return overridable().GetPositionInSetCore(); }

    std::int32_t AutomationPeer::GetSizeOfSet() { return overridable().GetSizeOfSetCore(); }

    std::int32_t AutomationPeer::GetLevel() { return overridable().GetLevelCore(); }

    Peers::AutomationLandmarkType AutomationPeer::GetLandmarkType() { return overridable().GetLandmarkTypeCore(); }

    hstring AutomationPeer::GetLocalizedLandmarkType() { return overridable().GetLocalizedLandmarkTypeCore(); }

    bool AutomationPeer::IsPeripheral() { return overridable().IsPeripheralCore(); }

    bool AutomationPeer::IsDataValidForForm() { return overridable().IsDataValidForFormCore(); }

    hstring AutomationPeer::GetFullDescription() { return overridable().GetFullDescriptionCore(); }

    std::int32_t AutomationPeer::GetCulture() { return overridable().GetCultureCore(); }

    Peers::AutomationHeadingLevel AutomationPeer::GetHeadingLevel() { return overridable().GetHeadingLevelCore(); }

    bool AutomationPeer::IsDialog() { return overridable().IsDialogCore(); }

    void AutomationPeer::ShowContextMenu() { overridable().ShowContextMenuCore(); }

    AutomationPeer::Peer AutomationPeer::EventsSource() { return eventSource.get(); }
}
#endif
