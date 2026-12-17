// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include "Controls.RadioButtons.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RadioButtons : generated::RadioButtonsT<RadioButtons>
    {
        RadioButtons();
        ~RadioButtons();
        void enable_test_hooks(bool);
        struct Metrics { int32_t rows{ -1 }, columns{ -1 }, larger{ -1 }; };
        Metrics metrics() const { return m_metrics; }
        static int32_t DefaultMaxColumns() { return 1; }
        static int32_t DefaultSelectedIndex() { return -1; }
        Visual ContainerFromIndex(int32_t);
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool transitions) override;

        Visual create_item(Xaml::ElementFactoryGetArgs const&);
        void recycle_item(Xaml::ElementFactoryRecycleArgs const&);

    private:
        using Repeater = Controls::ItemsRepeater;
        using Button = Controls::RadioButton;
        using Toggle = Primitives::ToggleButton;
        struct Item
        {
            explicit Item(mux::runtime::Lifetime& owner) : factory(owner), context(owner) {}
            mux::runtime::tracker_ref<Xaml::IElementFactory> factory;
            mux::runtime::tracker_ref<Object> context;
            Toggle::Checked_revoker checked;
            Toggle::Unchecked_revoker unchecked;
            bool wrapped{}, supplied{};
        };
        std::map<void*, Item> m_items;
        mux::runtime::tracker_ref<winrt::Windows::Foundation::Collections::IVector<Button>> m_pool{ tracking };
        weak_ref<Repeater> m_repeater;
        mux::runtime::tracker_ref<Object> m_selection{ tracking };
        Controls::ItemsSourceView::CollectionChanged_revoker m_changed;
        Repeater::ElementPrepared_revoker m_prepared;
        Repeater::ElementClearing_revoker m_clearing;
        Repeater::ElementIndexChanged_revoker m_shifted;
        Element::Loaded_revoker m_loaded;
        int32_t m_index{ -1 };
        bool m_ready{}, m_selecting{}, m_listening{}, m_refreshing{};

        void connect_layout();
        void disconnect_layout();
        bool m_observing{};
        Metrics m_metrics;
        weak_ref<Primitives::ColumnMajorUniformToLargestGridLayout> m_layout;
        event_token m_arranged{};
        std::optional<int64_t> m_layoutProperty;

        void disconnect();
        void set_source();
        void initialize_selection();
        void select(int32_t index);
        void prepare_item(Visual const&, int32_t index);
        void clear_item(Visual const&);
        void on_checked(Visual const&, bool);
        void getting_focus(Input::GettingFocusEventArgs const&);
        void refresh_set();
    };
}
