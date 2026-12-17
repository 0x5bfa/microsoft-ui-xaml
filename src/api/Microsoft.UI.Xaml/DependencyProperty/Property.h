// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <cmath>
#include <map>
#include <mutex>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

namespace mux::runtime
{
    namespace xaml = winrt::Microsoft::UI::Xaml;
    using Object = winrt::Windows::Foundation::IInspectable;
    using Identifier = xaml::DependencyProperty;

    // Descriptors are immutable and may be shared by all UI threads. No COM
    // references are acquired during static initialization.
    struct Property
    {
        std::wstring_view owner;
        std::wstring_view name;
        uint16_t xbfOwner;
        uint16_t xbfProperty;
        bool excludedFromVisualTree;
        bool attached;
        bool writable;
        Object (*initial)();
        bool (*equal)(Object const&, Object const&);
        void (*validate)(Object const&);
        bool (*applies)(Object const&);
        Object (*coerce)(Object const&);
    };

    extern std::span<Property const* const> const properties;

    struct Factory
    {
        std::wstring_view name;
        uint16_t xbfType;
        winrt::Windows::Foundation::IActivationFactory (*create)();
    };

    using TypeName = winrt::Windows::UI::Xaml::Interop::TypeName;
    Identifier register_property(winrt::hstring const&, TypeName const&, TypeName const&, xaml::PropertyMetadata const&, bool);
    Identifier find_property(Object const&, std::wstring_view name);
    Identifier find_attached_property(Object const&, std::wstring_view owner, std::wstring_view name);
    Object initial_value(Property const&);
    xaml::PropertyMetadata metadata(Property const&);
    void metadata_changed(Identifier const&, xaml::DependencyObject const&, Object const&, Object const&);
    Identifier property(Property const& descriptor);
    Property const& descriptor(Identifier const& id);
    Object unset_value();
    Object converted_value(uint16_t id, Object const& value, Object const& previous = nullptr);
    void release_identifiers();

    template<class T> bool applies_to(Object const& owner) { return !!owner.try_as<T>(); }

    template<class T> Object box(T const& value)
    {
        if constexpr (std::is_base_of_v<Object, T>) return value;
        else
        {
            // WinRT delegates derive from IUnknown and travel through XAML as
            // IReference<T>. Preserve a missing delegate as a null member.
            if constexpr (std::is_base_of_v<winrt::Windows::Foundation::IUnknown, T>)
                if (!value) return nullptr;
            return winrt::box_value(value);
        }
    }

    template<class T> T read(Object const& value)
    {
        if constexpr (std::is_base_of_v<Object, T>)
        {
            return value ? value.as<T>() : T{nullptr};
        }
        else
        {
            if constexpr (std::is_base_of_v<winrt::Windows::Foundation::IUnknown, T>)
                if (!value) return nullptr;
            return winrt::unbox_value<T>(value);
        }
    }

    template<class T> Object default_value()
    {
        if constexpr (std::is_base_of_v<Object, T>) return nullptr;
        else return box(T{});
    }

    template<class T> bool values_equal(Object const& a, Object const& b)
    {
        if (a == b) return true;
        if (!a || !b) return false;
        if constexpr (std::is_same_v<T, winrt::Windows::Foundation::IReference<bool>>)
            return read<T>(a).Value() == read<T>(b).Value();
        else if constexpr (std::is_base_of_v<Object, T>) return false;
        else if constexpr (std::is_floating_point_v<T>)
        {
            auto x = read<T>(a);
            auto y = read<T>(b);
            return x == y || (std::isnan(x) && std::isnan(y));
        }
        else return read<T>(a) == read<T>(b);
    }

    template<class T> void validate_value(Object const& value)
    {
        if constexpr (!std::is_base_of_v<winrt::Windows::Foundation::IUnknown, T>)
        {
            if (!value) throw winrt::hresult_invalid_argument();
        }
        try { (void)read<T>(value); }
        catch (winrt::hresult_no_interface const&) { throw winrt::hresult_invalid_argument(); }
    }
}
