// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation/AutomationElementIdentifiers/AutomationElementIdentifiers.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation/AutomationProperty/AutomationProperty.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Provider/IRawElementProviderSimple/IRawElementProviderSimple.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"
#include <UIAutomation.h>

namespace mux::runtime
{
    using namespace winrt;
    namespace peers = xaml::Automation::Peers;
    namespace automation = xaml::Automation;
    namespace patterns = xaml::Automation::Provider;
    using Peer = peers::AutomationPeer;
    using PeerImpl = peers::implementation::AutomationPeer;
    using Node = xaml::implementation::UIElement;
    using Pattern = peers::PatternInterface;
    using Raw = patterns::IRawElementProviderSimple;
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

        Simple provider(Raw const& value)
        {
            return value ? provider(get_self<patterns::implementation::IRawElementProviderSimple>(value)->peer.get()) : Simple{};
        }

        POINT origin() const
        {
            POINT point{};
            check_bool(ClientToScreen(window, &point));
            return point;
        }

        Point client_point(double x, double y) const
        {
            auto offset = origin();
            auto scale = root.get().RasterizationScale();
            return { float((x - offset.x) / scale), float((y - offset.y) / scale) };
        }
    };

    static BSTR string_value(hstring const& value)
    {
        return check_pointer(SysAllocStringLen(value.c_str(), value.size()));
    }

    struct Array
    {
        SAFEARRAY* value;
        Array(VARTYPE type, uint32_t size) : value(check_pointer(SafeArrayCreateVector(type, 0, size))) {}
        Array(Array const&) = delete;
        ~Array() { if (value) SafeArrayDestroy(value); }
        void put(LONG i, void* item) { check_hresult(SafeArrayPutElement(value, &i, item)); }
        SAFEARRAY* detach() { return std::exchange(value, nullptr); }
    };

    inline int color_ref(winrt::Windows::UI::Color const& value)
    {
        return int(RGB(value.R, value.G, value.B));
    }

    inline hstring from_bstr(BSTR value)
    {
        return value ? hstring(value, SysStringLen(value)) : hstring{};
    }

    template<class Items, class Put>
    SAFEARRAY* native_array(VARTYPE type, Items const& items, Put put)
    {
        uint32_t size{};
        if constexpr (requires { items.Size(); }) size = items.Size();
        else size = uint32_t(items.size());
        Array result(type, size);
        LONG index{};
        for (auto const& item : items) put(result, index++, item);
        return result.detach();
    }

    template<class Items>
    SAFEARRAY* integers(Items const& items)
    {
        return native_array(VT_I4, items, [](Array& array, LONG index, int32_t value) { array.put(index, &value); });
    }

    template<class Items>
    SAFEARRAY* doubles(Items const& items)
    {
        return native_array(VT_R8, items, [](Array& array, LONG index, double value) { array.put(index, &value); });
    }

    template<class Items>
    SAFEARRAY* providers(AutomationConnection& live, Items const& items)
    {
        return native_array(VT_UNKNOWN, items, [&](Array& array, LONG index, auto const& item)
        {
            array.put(index, live.provider(item).get());
        });
    }

    struct Variant : VARIANT
    {
        Variant() { VariantInit(this); }
        Variant(Variant const&) = delete;
        ~Variant() { VariantClear(this); }
        void detach_to(VARIANT* result) { *result = *this; vt = VT_EMPTY; }
        void set(hstring const& value) { bstrVal = string_value(value); vt = VT_BSTR; }
        void set(bool value) { boolVal = value ? VARIANT_TRUE : VARIANT_FALSE; vt = VT_BOOL; }
        void set(int value) { lVal = value; vt = VT_I4; }
        void set(double value) { dblVal = value; vt = VT_R8; }
        void array(VARTYPE type, SAFEARRAY* value) { parray = value; vt = VT_ARRAY | type; }
        void object(::IUnknown* value) { punkVal = value; vt = VT_UNKNOWN; }
        void set(Object const& value)
        {
            if (!value) return;
            if (auto text = value.try_as<hstring>()) set(*text);
            else if (auto flag = value.try_as<bool>()) set(*flag);
            else if (auto integer = value.try_as<int32_t>()) set(*integer);
            else if (auto number = value.try_as<double>()) set(*number);
            else if (auto single = value.try_as<float>()) set(double(*single));
            else if (auto color = value.try_as<winrt::Windows::UI::Color>()) set(color_ref(*color));
            else if (auto brush = value.try_as<xaml::Media::SolidColorBrush>()) set(color_ref(brush.Color()));
            else if (auto property = value.try_as<winrt::Windows::Foundation::IPropertyValue>())
            {
                // Boxed WinRT enums, including ToggleState and ExpandCollapseState.
                if (property.IsNumericScalar()) set(property.GetInt32());
            }
        }
    };

    template<class Items>
    SAFEARRAY* strings(Items const& items)
    {
        return native_array(VT_BSTR, items, [](Array& array, LONG index, hstring const& item)
        {
            Variant text;
            text.set(item);
            array.put(index, text.bstrVal);
        });
    }

    // UIA passes child elements and text ranges back to the provider. Only
    // unwrap our own COM objects, never cast a caller's interface to a fragment.
    struct __declspec(uuid("5D338F16-B684-49F8-94C8-EA3505CA3D31")) IProjectionSource : ::IUnknown
    {
        virtual HRESULT STDMETHODCALLTYPE GetProjection(::IUnknown** result) noexcept = 0;
    };

    template<class T>
    T projection(::IUnknown* native)
    {
        if (!native) throw hresult_invalid_argument();
        com_ptr<IProjectionSource> source;
        if (FAILED(native->QueryInterface(__uuidof(IProjectionSource), source.put_void()))) throw hresult_invalid_argument();
        com_ptr<::IUnknown> object;
        check_hresult(source->GetProjection(object.put()));
        if (auto value = object.try_as<T>()) return value;
        throw hresult_invalid_argument();
    }

    inline Raw projected_element(::IRawElementProviderSimple* native)
    {
        auto peer = projection<Peer>(native);
        return get_self<PeerImpl>(peer)->ProviderFromPeer(peer);
    }

    inline Simple native_element(AutomationConnection& live, Object const& object)
    {
        if (!object) return {};
        if (auto peer = object.try_as<Peer>()) return live.provider(peer);
        if (auto raw = object.try_as<Raw>()) return live.provider(raw);
        return object.as<::IRawElementProviderSimple>();
    }

    template<class T, class Read>
    Object vector_value(SAFEARRAY* array, VARTYPE type, Read read)
    {
        if (!array || SafeArrayGetDim(array) != 1) throw hresult_invalid_argument();
        VARTYPE elementType{};
        check_hresult(SafeArrayGetVartype(array, &elementType));
        if (elementType != type) throw hresult_invalid_argument();
        LONG first{}, last{};
        check_hresult(SafeArrayGetLBound(array, 1, &first));
        check_hresult(SafeArrayGetUBound(array, 1, &last));
        auto items = single_threaded_vector<T>();
        for (int64_t index = first; index <= last; ++index)
        {
            auto i = LONG(index);
            items.Append(read(&i));
        }
        return items.GetView();
    }

    inline Object projected_value(VARIANT const& value)
    {
        switch (value.vt)
        {
        case VT_EMPTY:
        case VT_NULL: return nullptr;
        case VT_BSTR: return box_value(from_bstr(value.bstrVal));
        case VT_BOOL: return box_value(value.boolVal != VARIANT_FALSE);
        case VT_I4: return box_value(int32_t(value.lVal));
        case VT_R8: return box_value(value.dblVal);
        case VT_UNKNOWN:
        {
            if (!value.punkVal) return nullptr;
            auto result = projection<Object>(value.punkVal);
            if (auto peer = result.try_as<Peer>()) return get_self<PeerImpl>(peer)->ProviderFromPeer(peer);
            return result;
        }
        case VT_ARRAY | VT_I4:
            return vector_value<int32_t>(value.parray, VT_I4, [&](LONG* index)
            {
                int32_t item{};
                check_hresult(SafeArrayGetElement(value.parray, index, &item));
                return item;
            });
        case VT_ARRAY | VT_R8:
            return vector_value<double>(value.parray, VT_R8, [&](LONG* index)
            {
                double item{};
                check_hresult(SafeArrayGetElement(value.parray, index, &item));
                return item;
            });
        case VT_ARRAY | VT_BSTR:
            return vector_value<hstring>(value.parray, VT_BSTR, [&](LONG* index)
            {
                Variant item;
                item.vt = VT_BSTR;
                item.bstrVal = nullptr;
                check_hresult(SafeArrayGetElement(value.parray, index, &item.bstrVal));
                return from_bstr(item.bstrVal);
            });
        case VT_ARRAY | VT_UNKNOWN:
            return vector_value<Peer>(value.parray, VT_UNKNOWN, [&](LONG* index)
            {
                com_ptr<::IUnknown> item;
                check_hresult(SafeArrayGetElement(value.parray, index, item.put()));
                return projection<Peer>(item.get());
            });
        default: throw hresult_invalid_argument();
        }
    }

    // Unrealized items and embedded inline elements can be connected through
    // their explicit parent without an independent visual root.
    inline Visual peer_owner(Peer peer)
    {
        while (peer)
        {
            auto impl = get_self<PeerImpl>(peer);
            if (auto owner = impl->owner.get(); owner && owner.XamlRoot()) return owner;
            peer = impl->explicitParent.get();
        }
        return nullptr;
    }

    // Fragments and pattern adapters may outlive their window. Revalidate the
    // association on every call and do not retain the visual or its apartment.
    struct ProviderTarget
    {
        std::weak_ptr<AutomationConnection> connection;
        weak_ref<Peer> target;

        template<class F> HRESULT with_peer(F&& f) const noexcept
        {
            try
            {
                auto live = connection.lock();
                auto peer = target.get();
                if (!live || !live->window || !peer) return UIA_E_ELEMENTNOTAVAILABLE;
                auto element = peer_owner(peer);
                auto root = live->root.get();
                if (!element || !root || element.XamlRoot() != root) return UIA_E_ELEMENTNOTAVAILABLE;
                f(*live, peer);
                return S_OK;
            }
            catch (...) { return to_hresult(); }
        }
    };

    // Each pattern has a distinct COM identity. In particular GetSelection
    // and get_IsReadOnly each have two unrelated meanings on the same peer.
    template<class Derived, class Native, class Projected, Pattern Kind>
    struct PatternAdapter : implements<Derived, Native, non_agile, no_weak_ref>, ProviderTarget
    {
        using Interface = Native;
        using Provider = Projected;
        using Extended = void;
        static constexpr Pattern kind = Kind;

        // For a synchronous property read, reuse the provider returned by
        // GetPattern. Never keep this reference on an adapter returned to UIA.
        Projected propertySource{ nullptr };
        PatternAdapter(ProviderTarget const& target, Projected const& source) :
            ProviderTarget(target), propertySource(source) {}

        // A projected provider may itself expose a native implementation.
        static com_ptr<Native> resolve(ProviderTarget const& target, Peer const& peer, bool property = false)
        {
            Object object = peer.GetPattern(Kind);
            if (auto native = object.try_as<Native>()) return native;
            if (auto projected = object.try_as<Projected>())
            {
                // A client can request the base pattern and then QI for v2.
                // Continue asking the peer for the original pattern in this case.
                using Upgrade = typename Derived::Extended;
                if constexpr (!std::is_void_v<Upgrade>)
                {
                    if (!property && object.try_as<typename Upgrade::Provider>())
                        return make<Upgrade>(target, nullptr);
                }
                return make<Derived>(target, property ? projected : nullptr);
            }
            return {};
        }

        template<class F> HRESULT apply(F&& f) noexcept
        {
            return with_peer([&](AutomationConnection& live, Peer const& peer)
            {
                auto provider = propertySource ? propertySource : peer.GetPattern(Kind).try_as<Projected>();
                if (!provider) throw hresult_no_interface();
                f(live, provider);
            });
        }

        template<class F> HRESULT call(F&& f) noexcept
        {
            return apply([&](AutomationConnection&, Projected const& provider) { f(provider); });
        }

        template<class T, class F> HRESULT read(T* result, F&& getter) noexcept
        {
            if (!result) return E_POINTER;
            *result = {};
            return apply([&](AutomationConnection& live, Projected const& provider)
            {
                auto value = std::invoke(getter, provider);
                using V = decltype(value);
                if constexpr (std::is_same_v<V, hstring>) *result = string_value(value);
                else if constexpr (std::is_same_v<V, Raw>) *result = live.provider(value).detach();
                else if constexpr (std::is_same_v<V, winrt::Windows::UI::Color>) *result = color_ref(value);
                else if constexpr (std::is_same_v<V, com_array<Raw>>) *result = providers(live, value);
                else if constexpr (std::is_same_v<V, com_array<hstring>>) *result = strings(value);
                else if constexpr (std::is_same_v<V, com_array<int32_t>>) *result = integers(value);
                else if constexpr (std::is_same_v<V, com_array<automation::AnnotationType>>)
                    *result = native_array(VT_I4, value, [](Array& array, LONG i, automation::AnnotationType type)
                    {
                        auto id = int(type);
                        array.put(i, &id);
                    });
                else *result = static_cast<T>(value);
            });
        }
    };
}
