// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once
#include "View.g.h"

namespace winrt::LegacyApp::implementation
{
    struct View : ViewT<View>
    {
        inline static ui::DependencyProperty registered{ nullptr };

        static ui::DependencyProperty AmountProperty()
        {
            using namespace winrt::Windows::UI::Xaml::Interop;
            if (!registered)
            {
                registered = ui::DependencyProperty::Register(L"Amount",
                    TypeName{ L"Int32", TypeKind::Primitive }, TypeName{ L"LegacyApp.View", TypeKind::Metadata },
                    ui::PropertyMetadata(box_value(int32_t{})));
            }
            return registered;
        }

        int32_t Amount() { return unbox_value<int32_t>(GetValue(AmountProperty())); }
        void Amount(int32_t value) { SetValue(AmountProperty(), box_value(value)); }
    };
}

namespace winrt::LegacyApp::factory_implementation
{
    struct View : ViewT<View, implementation::View> {};
}
