// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Composition.SystemBackdrops.h>
#include "Media.SystemBackdrop.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct SystemBackdrop : generated::SystemBackdropT<SystemBackdrop>
    {
        using Target = UI::Composition::ICompositionSupportsSystemBackdrop;
        using Configuration = UI::Composition::SystemBackdrops::SystemBackdropConfiguration;
        using Controller = UI::Composition::SystemBackdrops::ISystemBackdropControllerWithTargets;
        using Root = Xaml::XamlRoot;

        ~SystemBackdrop();
        Configuration GetDefaultSystemBackdropConfiguration(Target const&, Root const&);
        void OnTargetConnected(Target const&, Root const&);
        void OnTargetDisconnected(Target const&);
        // A derived XAML backdrop can react to changes. Built-in controllers
        // observe the configuration object directly.
        void OnDefaultSystemBackdropConfigurationChanged(Target const&, Root const&) {}

    protected:
        virtual Controller create_controller() { return nullptr; }
        void update_kind(UI::Composition::SystemBackdrops::MicaKind);

    private:
        struct Connection;
        std::vector<std::shared_ptr<Connection>> connections;
        std::shared_ptr<Connection> find(Target const&);
        void remove(std::shared_ptr<Connection> const&);
    };
}
