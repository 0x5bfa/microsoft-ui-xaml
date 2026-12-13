// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/AutomationElementIdentifiers/AutomationElementIdentifiers.mux.h"
#include "runtime/AutomationPeer/AutomationPeer.mux.h"
#include "runtime/AutomationProperty/AutomationProperty.mux.h"
#include "runtime/IRawElementProviderSimple/IRawElementProviderSimple.mux.h"
#include "runtime/UIElement/UIElement.mux.h"
#include "runtime/WinRT/Host.h"
#include <commctrl.h>
#include <UIAutomation.h>
#include "WinUI.automation.g.inl"

namespace mux::runtime
{
    using namespace winrt;
    namespace peers = xaml::Automation::Peers;
    namespace patterns = xaml::Automation::Provider;
    using Peer = peers::AutomationPeer;
    using PeerImpl = peers::implementation::AutomationPeer;
    using Node = xaml::implementation::UIElement;
    using Pattern = peers::PatternInterface;
    using Simple = com_ptr<::IRawElementProviderSimple>;

    static int runtime_id(Peer const& peer)
    {
        return int(get_self<PeerImpl>(peer)->id.Part2);
    }

    struct AutomationConnection : std::enable_shared_from_this<AutomationConnection>
    {
        HWND window{};
        weak_ref<xaml::XamlRoot> root;
        std::map<int, Simple> providers;

        Peer root_peer()
        {
            auto live = root.get();
            auto value = live ? live.Content() : nullptr;
            if (!value) return nullptr;
            if (auto peer = peers::FrameworkElementAutomationPeer::CreatePeerForElement(value)) return peer;
            // A layout-only root still needs an HWND fragment boundary.
            auto result = peers::FrameworkElementAutomationPeer(value.as<xaml::FrameworkElement>());
            Node::node(value).peer.set(result);
            return result;
        }

        Simple provider(Peer const& peer);

        POINT origin() const
        {
            POINT point{};
            check_bool(ClientToScreen(window, &point));
            return point;
        }
    };

    static BSTR string_value(hstring const& value)
    {
        return check_pointer(SysAllocStringLen(value.c_str(), value.size()));
    }

    struct Variant : VARIANT
    {
        Variant() { VariantInit(this); }
        Variant(Variant const&) = delete;
        ~Variant() { VariantClear(this); }
        void set(hstring const& value) { bstrVal = string_value(value); vt = VT_BSTR; }
        void set(bool value) { boolVal = value ? VARIANT_TRUE : VARIANT_FALSE; vt = VT_BOOL; }
        void set(int value) { lVal = value; vt = VT_I4; }
        void set(Object const& value)
        {
            if (!value) return;
            if (auto text = value.try_as<hstring>()) set(*text);
            else if (auto flag = value.try_as<bool>()) set(*flag);
            else if (auto integer = value.try_as<int32_t>()) set(*integer);
            else if (auto number = value.try_as<double>()) { dblVal = *number; vt = VT_R8; }
        }
    };

    struct Array
    {
        SAFEARRAY* value;
        Array(VARTYPE type, uint32_t size) : value(check_pointer(SafeArrayCreateVector(type, 0, size))) {}
        Array(Array const&) = delete;
        ~Array() { if (value) SafeArrayDestroy(value); }
        void put(LONG i, void* item) { check_hresult(SafeArrayPutElement(value, &i, item)); }
        SAFEARRAY* detach() { return std::exchange(value, nullptr); }
    };

    static Peer peer_for(patterns::IRawElementProviderSimple const& value)
    {
        if (!value) return nullptr;
        return get_self<patterns::implementation::IRawElementProviderSimple>(value)->peer.get();
    }

    // The UIA client may retain a fragment past unload. Never hold a visual or
    // an apartment alive for the sake of a stale accessibility reference.
    template<bool Root>
    struct Fragment : implements<Fragment<Root>, ::IRawElementProviderSimple, ::IRawElementProviderFragment,
        std::conditional_t<Root, ::IRawElementProviderFragmentRoot, no_weak_ref>, ::IInvokeProvider, ::IToggleProvider,
        ::IExpandCollapseProvider, ::ISelectionProvider, ::ISelectionItemProvider, ::IScrollProvider,
        ::IScrollItemProvider, ::IVirtualizedItemProvider, ::IItemContainerProvider,
        ::IGridProvider, ::IGridItemProvider, ::ITableProvider, ::ITableItemProvider, non_agile>
    {
        Fragment(std::shared_ptr<AutomationConnection> const& connection, Peer const& peer) :
            connection(connection), target(peer) {}

        std::weak_ptr<AutomationConnection> connection;
        weak_ref<Peer> target;

        template<class F> HRESULT with_peer(F&& f) noexcept
        {
            try
            {
                auto live = connection.lock();
                auto peer = target.get();
                if (!live || !live->window || !peer) return UIA_E_ELEMENTNOTAVAILABLE;
                auto element = get_self<PeerImpl>(peer)->owner.get();
                if (!element || !element.XamlRoot() || element.XamlRoot() != live->root.get())
                    return UIA_E_ELEMENTNOTAVAILABLE;
                f(*live, peer);
                return S_OK;
            }
            catch (...) { return to_hresult(); }
        }

        HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions* value) noexcept final
        {
            *value = ProviderOptions(ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading);
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(::IRawElementProviderSimple** result) noexcept final
        {
            *result = nullptr;
            return with_peer([&](auto& live, auto const&)
            {
                if constexpr (Root) check_hresult(UiaHostProviderFromHwnd(live.window, result));
            });
        }

        HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID id, ::IUnknown** result) noexcept final
        {
            *result = nullptr;
            return with_peer([&](auto&, Peer const& peer)
            {
                switch (id)
                {
                case UIA_InvokePatternId:
                    if (peer.GetPattern(Pattern::Invoke)) *result = static_cast<::IInvokeProvider*>(this);
                    break;
                case UIA_TogglePatternId:
                    if (peer.GetPattern(Pattern::Toggle)) *result = static_cast<::IToggleProvider*>(this);
                    break;
                case UIA_ExpandCollapsePatternId:
                    if (peer.GetPattern(Pattern::ExpandCollapse)) *result = static_cast<::IExpandCollapseProvider*>(this);
                    break;
                case UIA_ScrollPatternId:
                    if (peer.GetPattern(Pattern::Scroll)) *result = static_cast<::IScrollProvider*>(this);
                    break;
                case UIA_ScrollItemPatternId:
                    if (peer.GetPattern(Pattern::ScrollItem)) *result = static_cast<::IScrollItemProvider*>(this);
                    break;
                case UIA_VirtualizedItemPatternId:
                    if (peer.GetPattern(Pattern::VirtualizedItem)) *result = static_cast<::IVirtualizedItemProvider*>(this);
                    break;
                case UIA_ItemContainerPatternId:
                    if (peer.GetPattern(Pattern::ItemContainer)) *result = static_cast<::IItemContainerProvider*>(this);
                    break;
                case UIA_GridPatternId:
                    if (peer.GetPattern(Pattern::Grid)) *result = static_cast<::IGridProvider*>(this);
                    break;
                case UIA_GridItemPatternId:
                    if (peer.GetPattern(Pattern::GridItem)) *result = static_cast<::IGridItemProvider*>(this);
                    break;
                case UIA_TablePatternId:
                    if (peer.GetPattern(Pattern::Table)) *result = static_cast<::ITableProvider*>(this);
                    break;
                case UIA_TableItemPatternId:
                    if (peer.GetPattern(Pattern::TableItem)) *result = static_cast<::ITableItemProvider*>(this);
                    break;
                case UIA_SelectionPatternId:
                    if (peer.GetPattern(Pattern::Selection)) *result = static_cast<::ISelectionProvider*>(this);
                    break;
                case UIA_SelectionItemPatternId:
                    if (peer.GetPattern(Pattern::SelectionItem)) *result = static_cast<::ISelectionItemProvider*>(this);
                    break;
                }
                if (*result) (*result)->AddRef();
            });
        }

        HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID id, VARIANT* result) noexcept final
        {
            VariantInit(result);
            return with_peer([&](auto& live, Peer const& peer)
            {
                Variant value;
                switch (id)
                {
                case UIA_FrameworkIdPropertyId: value.set(hstring(L"WinUI")); break;
                case UIA_ProcessIdPropertyId: value.set(int(GetCurrentProcessId())); break;
                case UIA_ControlTypePropertyId: value.set(int(UIA_ButtonControlTypeId) + int(peer.GetAutomationControlType())); break;
                case UIA_LabeledByPropertyId:
                    if (auto label = peer.GetLabeledBy())
                    {
                        value.punkVal = live.provider(label).detach();
                        value.vt = VT_UNKNOWN;
                    }
                    break;
                case UIA_NamePropertyId: value.set(peer.GetName()); break;
                case UIA_ClassNamePropertyId: value.set(peer.GetClassName()); break;
                case UIA_AutomationIdPropertyId: value.set(peer.GetAutomationId()); break;
                case UIA_HelpTextPropertyId: value.set(peer.GetHelpText()); break;
                case UIA_AccessKeyPropertyId: value.set(peer.GetAccessKey()); break;
                case UIA_AcceleratorKeyPropertyId: value.set(peer.GetAcceleratorKey()); break;
                case UIA_ItemStatusPropertyId: value.set(peer.GetItemStatus()); break;
                case UIA_ItemTypePropertyId: value.set(peer.GetItemType()); break;
                case UIA_LocalizedControlTypePropertyId: value.set(peer.GetLocalizedControlType()); break;
                case UIA_FullDescriptionPropertyId: value.set(peer.GetFullDescription()); break;
                case UIA_LocalizedLandmarkTypePropertyId: value.set(peer.GetLocalizedLandmarkType()); break;
                case UIA_PositionInSetPropertyId: value.set(peer.GetPositionInSet()); break;
                case UIA_SizeOfSetPropertyId: value.set(peer.GetSizeOfSet()); break;
                case UIA_CulturePropertyId: value.set(peer.GetCulture()); break;
                case UIA_LevelPropertyId: value.set(peer.GetLevel()); break;
                case UIA_IsControlElementPropertyId: value.set(peer.IsControlElement()); break;
                case UIA_IsContentElementPropertyId: value.set(peer.IsContentElement()); break;
                case UIA_IsEnabledPropertyId: value.set(peer.IsEnabled()); break;
                case UIA_IsOffscreenPropertyId: value.set(peer.IsOffscreen()); break;
                case UIA_IsPasswordPropertyId: value.set(peer.IsPassword()); break;
                case UIA_HasKeyboardFocusPropertyId: value.set(peer.HasKeyboardFocus()); break;
                case UIA_IsKeyboardFocusablePropertyId: value.set(peer.IsKeyboardFocusable()); break;
                case UIA_IsRequiredForFormPropertyId: value.set(peer.IsRequiredForForm()); break;
                case UIA_IsDialogPropertyId: value.set(peer.IsDialog()); break;
                case UIA_IsPeripheralPropertyId: value.set(peer.IsPeripheral()); break;
                case UIA_IsDataValidForFormPropertyId: value.set(peer.IsDataValidForForm()); break;
                case UIA_OrientationPropertyId: value.set(int(peer.GetOrientation())); break;
                case UIA_LiveSettingPropertyId: value.set(int(peer.GetLiveSetting())); break;
                case UIA_LandmarkTypePropertyId: value.set(int(peer.GetLandmarkType())); break;
                case UIA_HeadingLevelPropertyId: value.set(int(peer.GetHeadingLevel())); break;
                }
                *result = value;
                value.vt = VT_EMPTY;
            });
        }

        HRESULT STDMETHODCALLTYPE Navigate(NavigateDirection direction, ::IRawElementProviderFragment** result) noexcept final
        {
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto next = peer.Navigate(peers::AutomationNavigationDirection(direction)).try_as<Peer>();
                if (next) *result = live.provider(next).template as<::IRawElementProviderFragment>().detach();
            });
        }

        HRESULT STDMETHODCALLTYPE GetRuntimeId(SAFEARRAY** result) noexcept final
        {
            *result = nullptr;
            return with_peer([&](auto&, Peer const& peer)
            {
                if constexpr (!Root)
                {
                    Array ids(VT_I4, 2);
                    int prefix = UiaAppendRuntimeId;
                    int id = runtime_id(peer);
                    ids.put(0, &prefix);
                    ids.put(1, &id);
                    *result = ids.detach();
                }
            });
        }

        HRESULT STDMETHODCALLTYPE get_BoundingRectangle(UiaRect* result) noexcept final
        {
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto r = peer.GetBoundingRectangle();
                auto origin = live.origin();
                auto scale = live.root.get().RasterizationScale();
                *result = { origin.x + scale * r.X, origin.y + scale * r.Y, scale * r.Width, scale * r.Height };
            });
        }

        HRESULT STDMETHODCALLTYPE GetEmbeddedFragmentRoots(SAFEARRAY** result) noexcept final
        {
            *result = nullptr;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE SetFocus() noexcept final
        {
            return with_peer([](auto&, Peer const& peer) { peer.SetFocus(); });
        }

        HRESULT STDMETHODCALLTYPE get_FragmentRoot(::IRawElementProviderFragmentRoot** result) noexcept final
        {
            *result = nullptr;
            return with_peer([&](auto& live, auto const&) { *result = live.provider(live.root_peer()).template as<::IRawElementProviderFragmentRoot>().detach(); });
        }

        HRESULT STDMETHODCALLTYPE ElementProviderFromPoint(double x, double y, ::IRawElementProviderFragment** result) noexcept
        {
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto origin = live.origin();
                auto scale = live.root.get().RasterizationScale();
                auto child = peer.GetElementFromPoint({ float((x - origin.x) / scale), float((y - origin.y) / scale) }).try_as<Peer>();
                if (child) *result = live.provider(child).template as<::IRawElementProviderFragment>().detach();
            });
        }
        HRESULT STDMETHODCALLTYPE GetFocus(::IRawElementProviderFragment** result) noexcept
        {
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                if (auto child = peer.GetFocusedElement().try_as<Peer>()) *result = live.provider(child).template as<::IRawElementProviderFragment>().detach();
            });
        }

        template<class T, class F> HRESULT pattern(Pattern id, F f) noexcept
        {
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto obj = peer.GetPattern(id).try_as<T>();
                if (!obj) throw hresult_no_interface();
                f(live, obj);
            });
        }

        HRESULT STDMETHODCALLTYPE Scroll(::ScrollAmount horizontal, ::ScrollAmount vertical) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                value.Scroll(xaml::Automation::ScrollAmount(horizontal), xaml::Automation::ScrollAmount(vertical));
            });
        }
        HRESULT STDMETHODCALLTYPE SetScrollPercent(double horizontal, double vertical) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                value.SetScrollPercent(horizontal, vertical);
            });
        }
        HRESULT STDMETHODCALLTYPE get_HorizontallyScrollable(BOOL* result) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                *result = value.HorizontallyScrollable();
            });
        }
        HRESULT STDMETHODCALLTYPE get_VerticallyScrollable(BOOL* result) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                *result = value.VerticallyScrollable();
            });
        }
        HRESULT STDMETHODCALLTYPE get_HorizontalViewSize(double* result) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                *result = value.HorizontalViewSize();
            });
        }
        HRESULT STDMETHODCALLTYPE get_VerticalViewSize(double* result) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                *result = value.VerticalViewSize();
            });
        }
        HRESULT STDMETHODCALLTYPE get_HorizontalScrollPercent(double* result) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                *result = value.HorizontalScrollPercent();
            });
        }
        HRESULT STDMETHODCALLTYPE get_VerticalScrollPercent(double* result) noexcept final
        {
            return pattern<patterns::IScrollProvider>(Pattern::Scroll, [&](auto&, auto const& value)
            {
                *result = value.VerticalScrollPercent();
            });
        }
        HRESULT STDMETHODCALLTYPE ScrollIntoView() noexcept final
        {
            return pattern<patterns::IScrollItemProvider>(Pattern::ScrollItem, [](auto&, auto const& value)
            {
                value.ScrollIntoView();
            });
        }
        HRESULT STDMETHODCALLTYPE Realize() noexcept final
        {
            return pattern<patterns::IVirtualizedItemProvider>(Pattern::VirtualizedItem, [](auto&, auto const& value)
            {
                value.Realize();
            });
        }
        HRESULT STDMETHODCALLTYPE FindItemByProperty(::IRawElementProviderSimple* start, PROPERTYID id, VARIANT match,
            ::IRawElementProviderSimple** result) noexcept final
        {
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto container = peer.GetPattern(Pattern::ItemContainer).as<patterns::IItemContainerProvider>();
                if (!container) throw hresult_no_interface();
                patterns::IRawElementProviderSimple after{ nullptr };
                if (start)
                {
                    for (auto const& item : peer.GetChildren())
                        if (live.provider(item).get() == start)
                        {
                            after = get_self<PeerImpl>(peer)->ProviderFromPeer(item);
                            break;
                        }
                    if (!after) throw hresult_invalid_argument();
                }
                using Id = xaml::Automation::AutomationElementIdentifiers;
                xaml::Automation::AutomationProperty key{ nullptr };
                Object value{ nullptr };
                if (id)
                {
                    if (id == UIA_NamePropertyId) key = Id::NameProperty();
                    else if (id == UIA_AutomationIdPropertyId) key = Id::AutomationIdProperty();
                    else if (id == UIA_ClassNamePropertyId) key = Id::ClassNameProperty();
                    else throw hresult_invalid_argument();
                    if (match.vt != VT_BSTR) throw hresult_invalid_argument();
                    value = box_value(hstring(match.bstrVal, SysStringLen(match.bstrVal)));
                }
                if (auto found = container.FindItemByProperty(after, key, value))
                    *result = live.provider(peer_for(found)).detach();
            });
        }

        HRESULT STDMETHODCALLTYPE Invoke() noexcept final
        {
            return pattern<patterns::IInvokeProvider>(Pattern::Invoke, [](auto&, auto const& value) { value.Invoke(); });
        }
        HRESULT STDMETHODCALLTYPE Toggle() noexcept final
        {
            return pattern<patterns::IToggleProvider>(Pattern::Toggle, [](auto&, auto const& value) { value.Toggle(); });
        }
        HRESULT STDMETHODCALLTYPE Expand() noexcept final
        {
            return pattern<patterns::IExpandCollapseProvider>(Pattern::ExpandCollapse, [](auto&, auto const& value) { value.Expand(); });
        }
        HRESULT STDMETHODCALLTYPE Collapse() noexcept final
        {
            return pattern<patterns::IExpandCollapseProvider>(Pattern::ExpandCollapse, [](auto&, auto const& value) { value.Collapse(); });
        }
        HRESULT STDMETHODCALLTYPE Select() noexcept final
        {
            return pattern<patterns::ISelectionItemProvider>(Pattern::SelectionItem, [](auto&, auto const& value) { value.Select(); });
        }
        HRESULT STDMETHODCALLTYPE AddToSelection() noexcept final
        {
            return pattern<patterns::ISelectionItemProvider>(Pattern::SelectionItem, [](auto&, auto const& value) { value.AddToSelection(); });
        }
        HRESULT STDMETHODCALLTYPE RemoveFromSelection() noexcept final
        {
            return pattern<patterns::ISelectionItemProvider>(Pattern::SelectionItem, [](auto&, auto const& value) { value.RemoveFromSelection(); });
        }
        HRESULT STDMETHODCALLTYPE get_ToggleState(::ToggleState* result) noexcept final
        {
            return pattern<patterns::IToggleProvider>(Pattern::Toggle, [&](auto&, auto const& value)
            {
                *result = ::ToggleState(value.ToggleState());
            });
        }
        HRESULT STDMETHODCALLTYPE get_ExpandCollapseState(::ExpandCollapseState* result) noexcept final
        {
            return pattern<patterns::IExpandCollapseProvider>(Pattern::ExpandCollapse, [&](auto&, auto const& value)
            {
                *result = ::ExpandCollapseState(value.ExpandCollapseState());
            });
        }
        HRESULT STDMETHODCALLTYPE get_IsSelected(BOOL* result) noexcept final
        {
            return pattern<patterns::ISelectionItemProvider>(Pattern::SelectionItem, [&](auto&, auto const& value)
            {
                *result = BOOL(value.IsSelected());
            });
        }
        HRESULT STDMETHODCALLTYPE get_CanSelectMultiple(BOOL* result) noexcept final
        {
            return pattern<patterns::ISelectionProvider>(Pattern::Selection, [&](auto&, auto const& value)
            {
                *result = BOOL(value.CanSelectMultiple());
            });
        }
        HRESULT STDMETHODCALLTYPE get_IsSelectionRequired(BOOL* result) noexcept final
        {
            return pattern<patterns::ISelectionProvider>(Pattern::Selection, [&](auto&, auto const& value)
            {
                *result = BOOL(value.IsSelectionRequired());
            });
        }
        static SAFEARRAY* providers(AutomationConnection& live, com_array<patterns::IRawElementProviderSimple> const& items)
        {
            Array values(VT_UNKNOWN, items.size());
            LONG index{};
            for (auto const& item : items) values.put(index++, live.provider(peer_for(item)).get());
            return values.detach();
        }
        HRESULT STDMETHODCALLTYPE GetSelection(SAFEARRAY** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::ISelectionProvider>(Pattern::Selection, [&](auto& live, auto const& value)
            {
                *result = providers(live, value.GetSelection());
            });
        }
        HRESULT STDMETHODCALLTYPE GetRowHeaders(SAFEARRAY** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::ITableProvider>(Pattern::Table, [&](auto& live, auto const& value)
            {
                *result = providers(live, value.GetRowHeaders());
            });
        }
        HRESULT STDMETHODCALLTYPE GetColumnHeaders(SAFEARRAY** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::ITableProvider>(Pattern::Table, [&](auto& live, auto const& value)
            {
                *result = providers(live, value.GetColumnHeaders());
            });
        }
        HRESULT STDMETHODCALLTYPE GetRowHeaderItems(SAFEARRAY** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::ITableItemProvider>(Pattern::TableItem, [&](auto& live, auto const& value)
            {
                *result = providers(live, value.GetRowHeaderItems());
            });
        }
        HRESULT STDMETHODCALLTYPE GetColumnHeaderItems(SAFEARRAY** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::ITableItemProvider>(Pattern::TableItem, [&](auto& live, auto const& value)
            {
                *result = providers(live, value.GetColumnHeaderItems());
            });
        }
        HRESULT STDMETHODCALLTYPE get_ColumnCount(int* result) noexcept final
        {
            return pattern<patterns::IGridProvider>(Pattern::Grid, [&](auto&, auto const& value)
            {
                *result = value.ColumnCount();
            });
        }
        HRESULT STDMETHODCALLTYPE get_RowCount(int* result) noexcept final
        {
            return pattern<patterns::IGridProvider>(Pattern::Grid, [&](auto&, auto const& value)
            {
                *result = value.RowCount();
            });
        }
        HRESULT STDMETHODCALLTYPE get_Row(int* result) noexcept final
        {
            return pattern<patterns::IGridItemProvider>(Pattern::GridItem, [&](auto&, auto const& value)
            {
                *result = value.Row();
            });
        }
        HRESULT STDMETHODCALLTYPE get_Column(int* result) noexcept final
        {
            return pattern<patterns::IGridItemProvider>(Pattern::GridItem, [&](auto&, auto const& value)
            {
                *result = value.Column();
            });
        }
        HRESULT STDMETHODCALLTYPE get_RowSpan(int* result) noexcept final
        {
            return pattern<patterns::IGridItemProvider>(Pattern::GridItem, [&](auto&, auto const& value)
            {
                *result = value.RowSpan();
            });
        }
        HRESULT STDMETHODCALLTYPE get_ColumnSpan(int* result) noexcept final
        {
            return pattern<patterns::IGridItemProvider>(Pattern::GridItem, [&](auto&, auto const& value)
            {
                *result = value.ColumnSpan();
            });
        }
        HRESULT STDMETHODCALLTYPE get_RowOrColumnMajor(::RowOrColumnMajor* result) noexcept final
        {
            return pattern<patterns::ITableProvider>(Pattern::Table, [&](auto&, auto const& value)
            {
                *result = static_cast<::RowOrColumnMajor>(value.RowOrColumnMajor());
            });
        }
        HRESULT STDMETHODCALLTYPE GetItem(int row, int column, ::IRawElementProviderSimple** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::IGridProvider>(Pattern::Grid, [&](auto& live, auto const& value)
            {
                if (auto item = value.GetItem(row, column)) *result = live.provider(peer_for(item)).detach();
            });
        }
        HRESULT STDMETHODCALLTYPE get_ContainingGrid(::IRawElementProviderSimple** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::IGridItemProvider>(Pattern::GridItem, [&](auto& live, auto const& value)
            {
                if (auto grid = value.ContainingGrid()) *result = live.provider(peer_for(grid)).detach();
            });
        }
        HRESULT STDMETHODCALLTYPE get_SelectionContainer(::IRawElementProviderSimple** result) noexcept final
        {
            *result = nullptr;
            return pattern<patterns::ISelectionItemProvider>(Pattern::SelectionItem, [&](auto& live, auto const& pattern)
            {
                *result = live.provider(peer_for(pattern.SelectionContainer())).detach();
            });
        }
    };

    Simple AutomationConnection::provider(Peer const& peer)
    {
        if (!peer || !window) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        auto id = runtime_id(peer);
        if (auto it = providers.find(id); it != providers.end()) return it->second;
        auto result = peer == root_peer() ? make<Fragment<true>>(shared_from_this(), peer) :
            make<Fragment<false>>(shared_from_this(), peer);
        return providers.emplace(id, result).first->second;
    }

    static LRESULT CALLBACK accessibility_proc(HWND hwnd, UINT msg, WPARAM w, LPARAM l,
        UINT_PTR id, DWORD_PTR data) noexcept
    {
        auto connection = reinterpret_cast<AutomationConnection*>(data);
        if (msg == WM_GETOBJECT && LONG(l) == UiaRootObjectId)
        {
            try
            {
                auto pin = connection->shared_from_this();
                if (auto peer = pin->root_peer())
                    return UiaReturnRawElementProvider(hwnd, w, l, pin->provider(peer).get());
            }
            catch (...) { return 0; }
        }
        if (msg == WM_NCDESTROY)
        {
            RemoveWindowSubclass(hwnd, accessibility_proc, id);
            connection->window = nullptr;
        }
        return DefSubclassProc(hwnd, msg, w, l);
    }

    std::shared_ptr<AutomationConnection> attach_automation(HWND window, xaml::XamlRoot const& root)
    {
        auto state = std::make_shared<AutomationConnection>();
        state->window = window;
        state->root = root;
        auto data = reinterpret_cast<DWORD_PTR>(state.get());
        check_bool(SetWindowSubclass(window, accessibility_proc, data, data));
        return state;
    }

    void detach_automation(std::shared_ptr<AutomationConnection>& state)
    {
        auto pin = std::move(state);
        if (!pin) return;
        if (auto hwnd = std::exchange(pin->window, nullptr))
        {
            RemoveWindowSubclass(hwnd, accessibility_proc, reinterpret_cast<UINT_PTR>(pin.get()));
            UiaReturnRawElementProvider(hwnd, 0, 0, nullptr);
        }
        auto providers = std::move(pin->providers);
        for (auto& [id, provider] : providers) UiaDisconnectProvider(provider.get());
    }

    void automation_disconnected(Visual const& value)
    {
        auto& node = Node::node(value);
        auto host = node.host();
        auto live = host ? host->automation : nullptr;
        if (!live) return;
        if (auto peer = node.peer.get())
        {
            auto entry = live->providers.extract(runtime_id(peer));
            if (entry) UiaDisconnectProvider(entry.mapped().get());
        }
    }

    static Simple event_provider(Peer peer)
    {
        if (!UiaClientsAreListening()) return {};
        while (auto source = peer.EventsSource()) peer = source;
        auto owner = get_self<PeerImpl>(peer)->owner.get();
        auto host = owner ? Node::node(owner).host() : nullptr;
        if (!host || !host->automation || !host->automation->window) return {};
        return host->automation->provider(peer);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    Automation::AutomationProperty AutomationElementIdentifiers::AcceleratorKeyProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AcceleratorKeyPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AccessKeyProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AccessKeyPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AutomationIdProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AutomationIdPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::BoundingRectangleProperty()
    {
        static auto value = make<AutomationProperty>(UIA_BoundingRectanglePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ClassNameProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ClassNamePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ClickablePointProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ClickablePointPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ControlTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ControlTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HasKeyboardFocusProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HasKeyboardFocusPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HelpTextProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HelpTextPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsContentElementProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsContentElementPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsControlElementProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsControlElementPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsEnabledProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsEnabledPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsKeyboardFocusableProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsKeyboardFocusablePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsOffscreenProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsOffscreenPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsPasswordProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsPasswordPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsRequiredForFormProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsRequiredForFormPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ItemStatusProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ItemStatusPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ItemTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ItemTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LabeledByProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LabeledByPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LocalizedControlTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LocalizedControlTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::NameProperty()
    {
        static auto value = make<AutomationProperty>(UIA_NamePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::OrientationProperty()
    {
        static auto value = make<AutomationProperty>(UIA_OrientationPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LiveSettingProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LiveSettingPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ControlledPeersProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ControllerForPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::PositionInSetProperty()
    {
        static auto value = make<AutomationProperty>(UIA_PositionInSetPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::SizeOfSetProperty()
    {
        static auto value = make<AutomationProperty>(UIA_SizeOfSetPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LevelProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LevelPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AnnotationsProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AnnotationObjectsPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LandmarkTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LandmarkTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LocalizedLandmarkTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LocalizedLandmarkTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsPeripheralProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsPeripheralPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsDataValidForFormProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsDataValidForFormPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FullDescriptionProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FullDescriptionPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::DescribedByProperty()
    {
        static auto value = make<AutomationProperty>(UIA_DescribedByPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FlowsToProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FlowsToPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FlowsFromProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FlowsFromPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::CultureProperty()
    {
        static auto value = make<AutomationProperty>(UIA_CulturePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HeadingLevelProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HeadingLevelPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsDialogProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsDialogPropertyId);
        return value;
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using namespace mux::runtime;

    static int automation_event(AutomationEvents event)
    {
        static constexpr int events[] = {
            UIA_ToolTipOpenedEventId,
            UIA_ToolTipClosedEventId,
            UIA_MenuOpenedEventId,
            UIA_MenuClosedEventId,
            UIA_AutomationFocusChangedEventId,
            UIA_Invoke_InvokedEventId,
            UIA_SelectionItem_ElementAddedToSelectionEventId,
            UIA_SelectionItem_ElementRemovedFromSelectionEventId,
            UIA_SelectionItem_ElementSelectedEventId,
            UIA_Selection_InvalidatedEventId,
            UIA_Text_TextSelectionChangedEventId,
            UIA_Text_TextChangedEventId,
            UIA_AsyncContentLoadedEventId,
            UIA_AutomationPropertyChangedEventId,
            UIA_StructureChangedEventId,
            UIA_Drag_DragStartEventId,
            UIA_Drag_DragCancelEventId,
            UIA_Drag_DragCompleteEventId,
            UIA_DropTarget_DragEnterEventId,
            UIA_DropTarget_DragLeaveEventId,
            UIA_DropTarget_DroppedEventId,
            UIA_LiveRegionChangedEventId,
            UIA_InputReachedTargetEventId,
            UIA_InputReachedOtherElementEventId,
            UIA_InputDiscardedEventId,
            UIA_Window_WindowClosedEventId,
            UIA_Window_WindowOpenedEventId,
            UIA_TextEdit_ConversionTargetChangedEventId,
            UIA_TextEdit_TextChangedEventId,
            UIA_LayoutInvalidatedEventId,
            UIA_NotificationEventId,
        };
        if (uint32_t(event) >= std::size(events)) throw hresult_invalid_argument();
        return events[uint32_t(event)];
    }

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
        if (auto provider = event_provider(get_strong().as<Peer>()))
        {
            Variant before, after;
            before.set(oldValue);
            after.set(newValue);
            auto id = get_self<Automation::implementation::AutomationProperty>(property)->id;
            check_hresult(UiaRaiseAutomationPropertyChangedEvent(provider.get(), id, before, after));
        }
    }

    void AutomationPeer::RaiseStructureChangedEvent(AutomationStructureChangeType const& change, Peer const& child)
    {
        if (auto provider = event_provider(get_strong().as<Peer>()))
        {
            int ids[]{ UiaAppendRuntimeId, runtime_id(child ? child : get_strong().as<Peer>()) };
            check_hresult(UiaRaiseStructureChangedEvent(provider.get(), ::StructureChangeType(change), ids, 2));
        }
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
}
