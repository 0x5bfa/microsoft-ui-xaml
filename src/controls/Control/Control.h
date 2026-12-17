// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Control.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Control : generated::ControlT<Control>
    {
        void RemoveFocusEngagement();
        void engagement_changed();
        bool engaged{};
        bool ApplyTemplate();
        bool GoToElementStateCore(hstring const&, bool) override;
        void apply_validation();
        void prepare() override;
        Xaml::DependencyObject GetTemplateChild(hstring const&);
        virtual void update_state(bool);
        virtual Visual default_content();
        void template_child(Visual const&);
        void template_binding(Element const&, Identifier const&, Identifier const&);
        void clear_template_bindings();
        std::vector<std::pair<Identifier, int64_t>> templateTokens;
        Visuals children() override;
        static bool DefaultIsEnabled();
        Object initial(Property const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        bool enabled() override;
        void paint(Surface&, Rect const&, double) override;
        Xaml::Thickness inset() override;
        bool applied{};
        mux::runtime::tracker_ref<Visual> visual{ tracking };
    };
}
