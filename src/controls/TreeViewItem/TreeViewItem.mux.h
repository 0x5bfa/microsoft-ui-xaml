// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewItem.mux.g.h"
#include "Controls.TreeViewItemTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewItem : generated::TreeViewItemT<TreeViewItem>
    {
        using Node = Controls::TreeViewNode;
        using Tree = Controls::TreeView;
        using Settings = Controls::TreeViewItemTemplateSettings;
        using SettingsImpl = implementation::TreeViewItemTemplateSettings;
        TreeViewItem();
        static double DefaultGlyphOpacity() { return 1.0; }
        static double DefaultGlyphSize() { return 8.0; }
        static hstring DefaultExpandedGlyph() { return L"\uE70D"; }
        static hstring DefaultCollapsedGlyph() { return L"\uE76C"; }
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void bind_node(Tree const&, Node const&);
        void refresh();
        void drag_count_tree(int32_t);
        weak_ref<Node> current;
        weak_ref<Tree> tree;
    private:
        void connect_parts(Visual const&, Controls::CheckBox const&);
        void sync_to_node();
        weak_ref<Controls::CheckBox> check;
        weak_ref<Visual> chevron;
        weak_ref<Controls::TextBlock> glyph;
        weak_ref<Controls::StackPanel> panel;
        event_token pressedToken{}, checkedToken{}, uncheckedToken{};
        bool updating{}, cycled{};
    };
}
