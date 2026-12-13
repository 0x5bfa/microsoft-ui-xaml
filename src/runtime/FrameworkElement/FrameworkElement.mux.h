// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkElement.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct FrameworkElement : generated::FrameworkElementT<FrameworkElement>
    {
        using Element = Xaml::FrameworkElement;
        using Dictionary = Xaml::ResourceDictionary;
        Element element() { return get_strong().as<Element>(); }
        static bool DefaultAllowFocusOnInteraction() { return true; }
        static Xaml::ElementTheme DefaultActualTheme();
        static double DefaultWidth() { return NAN; }
        static double DefaultHeight() { return NAN; }
        static double DefaultMaxWidth() { return INFINITY; }
        static double DefaultMaxHeight() { return INFINITY; }
        static Xaml::HorizontalAlignment DefaultHorizontalAlignment() { return Xaml::HorizontalAlignment::Stretch; }
        static Xaml::VerticalAlignment DefaultVerticalAlignment() { return Xaml::VerticalAlignment::Stretch; }
        void context_changed() override;
        Object initial(Property const&) override;
        void loaded(bool live, bool deferred) override;
        bool IsLoaded() { return !pendingLoad && !!root.get(); }
        Xaml::DependencyObject Parent() { return root.get() ? visual_parent() : nullptr; }
        Object FindName(hstring const&);
        Object find_in_scope(hstring const&);
        weak_ref<Element> templatedParent;
        // Elements live in the visual tree. Other named objects and deferred
        // children share the template's scope without extending their lifetime.
        std::map<hstring, std::function<Object()>> namedObjects;
        bool scopeRoot{}, parsingStyle{}, pendingStyle{}, themedStyle{};
        void prepare() override;
        void set_parsed_style(Object const&);
        std::optional<Object> resource(hstring const&);
        std::optional<Object> resource_key(Object const& key);
        void resolve_style(bool refresh);
        mux::runtime::tracker_ref<Xaml::Style> implicitStyle{ tracking };
        bool stylePrepared{};
        winrt::Windows::Foundation::Uri BaseUri() { tracking.check_thread(); return baseUri; }
        static void DeferTree(Xaml::DependencyObject const&);
        void InvalidateViewport() { InvalidateArrange(); }
        std::function<void()> defer;
        winrt::Windows::Foundation::Uri baseUri{ nullptr };
        Xaml::TriggerCollection Triggers();
        mux::runtime::tracker_ref<Xaml::TriggerCollection> triggers{ tracking };
        Dictionary Resources();
        void Resources(Dictionary const&);
        void SetThemeResourceBinding(Identifier const&, hstring const&);
        struct ResourceTarget
        {
            weak_ref<Xaml::DependencyObject> target;
            Property const* property;
            hstring name;
        };
        std::vector<ResourceTarget> resourceTargets;
        void refresh_resources();
        void SetBinding(Identifier const&, Data::BindingBase const&);
        void local_write(Property const&, bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void apply_style(Xaml::Style const&);
        Size measure_core(Size size) override;
        void arrange_core(Rect const&) override;
        virtual Size MeasureOverride(Size const&);
        virtual Size ArrangeOverride(Size const&);
        virtual void OnApplyTemplate() {}
        virtual bool GoToElementStateCore(hstring const&, bool);
        bool go_to_state(hstring const& name, bool transitions) { return overridable().GoToElementStateCore(name, transitions); }
        using Groups = winrt::Windows::Foundation::Collections::IVector<Xaml::VisualStateGroup>;
        mux::runtime::tracker_ref<Groups> groups{ tracking };
        virtual Xaml::Thickness inset() { return {}; }
        mux::runtime::tracker_ref<Dictionary> resources{ tracking };
        std::set<Property const*> styled;
        std::map<Property const*, hstring> resource_keys;
    };
}
