// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.RevealBorderLight.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/MaterialHelperTestApi/MaterialResources.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct RevealBorderLight : generated::RevealBorderLightT<RevealBorderLight>
    {
        using Theme = UI::Xaml::ApplicationTheme;
        using XamlLightType = UI::Xaml::Media::XamlLight;
        static hstring id(Theme theme)
        {
            return theme == Theme::Light ? L"Microsoft.UI.Xaml.Media.RevealBorderLight_LightTheme" :
                L"Microsoft.UI.Xaml.Media.RevealBorderLight_DarkTheme";
        }
        hstring GetId() override { return id(theme); }
        void OnConnected(Element const&) override;
        void OnDisconnected(Element const&) override;
        static void attach(Element const&, bool);
        static XamlLightType find(Theme, bool);
        bool on{}, wide{};
        Theme theme{ Theme::Dark };

    private:
        void refresh();
        void release(Element const&);
        void switch_light(bool);
        UI::Xaml::Media::implementation::MaterialSubscription materials;
        std::vector<std::pair<std::wstring_view, event_token>> handlers;
        UI::Composition::CompositionScopedBatch::Completed_revoker completion;
        mux::runtime::tracker_ref<UI::Composition::CompositionPropertySet> pointer{ tracking };
        bool captureLost{};
    };
}
