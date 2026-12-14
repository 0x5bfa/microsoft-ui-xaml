// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"
#include "runtime/Microsoft.UI.Xaml/SetterBase/SetterBase.mux.h"
#include "runtime/Microsoft.UI.Xaml/SetterBaseCollection/SetterBaseCollection.mux.h"

#include "Style.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct Style : StyleT<Style, DependencyObject>
    {
        using TypeName = mux::runtime::TypeName;
        Style() = default;
        explicit Style(TypeName const& value) : type(value) {}
        bool IsSealed() { return sealed; }
        void check() { if (sealed) throw hresult_illegal_method_call(); }
        TypeName TargetType() { return type; }
        void TargetType(TypeName const& value) { check(); type = value; }
        Xaml::Style BasedOn() { return parent.get(); }
        void BasedOn(Xaml::Style const& value) { check(); parent.set(value); }
        Xaml::SetterBaseCollection Setters()
        {
            if (!setters.get()) setters.set(make<SetterBaseCollection>());
            return setters.get();
        }
        void Seal()
        {
            if (sealed) return;
            if (sealing) throw hresult_invalid_argument();
            sealing = true;
            try
            {
                if (auto base = BasedOn()) base.Seal();
                auto list = Setters();
                for (auto const& item : list)
                    if (!item.as<Xaml::Setter>().Property()) throw hresult_invalid_argument();
                for (auto const& item : list) get_self<SetterBase>(item)->sealed = true;
                get_self<SetterBaseCollection>(list)->validate = [](auto&, auto&) { throw hresult_illegal_method_call(); };
                sealed = true;
            }
            catch (...) { sealing = false; throw; }
            sealing = false;
        }
        bool sealed{}, sealing{};
        TypeName type{};
        mux::runtime::tracker_ref<Xaml::Style> parent{ tracking };
        mux::runtime::tracker_ref<Xaml::SetterBaseCollection> setters{ tracking };
    };
}
