// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Style.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Style::Style(TypeName const& value) : type(value) {}

    bool Style::IsSealed() { return sealed; }

    void Style::check() { if (sealed) throw hresult_illegal_method_call(); }

    Style::TypeName Style::TargetType() { return type; }

    void Style::TargetType(TypeName const& value) { check(); type = value; }

    Xaml::Style Style::BasedOn() { return parent.get(); }

    void Style::BasedOn(Xaml::Style const& value) { check(); parent.set(value); }

    Xaml::SetterBaseCollection Style::Setters()
    {
            if (!setters.get()) setters.set(make<SetterBaseCollection>());
            return setters.get();
        }

    void Style::Seal()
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
}
