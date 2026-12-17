// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_XBF)
    void FrameworkElement::DeferTree(Xaml::DependencyObject const& value)
    {
        auto element = value.try_as<Xaml::FrameworkElement>();
        if (!element) throw hresult_invalid_argument();
        auto owner = get_self<FrameworkElement>(element);
        owner->tracking.check_thread();
        auto action = std::exchange(owner->defer, {});
        if (!action) throw hresult_invalid_argument();
        try { action(); }
        catch (...) { owner->defer = std::move(action); throw; }
    }
#elif defined(WINUI_XAML_VALUES_1)
    void FrameworkElement::SetBinding(Identifier const& dp, Data::BindingBase const& value)
    {
        bind(dp, value, templatedParent.get());
        resource_keys.erase(&descriptor(dp));
    }
#elif defined(WINUI_XAML_VALUES_2)
    void FrameworkElement::local_write(Property const& key, bool clear)
    {
        resource_keys.erase(&key);
        // A local null and an unset Style have the same projected value but
        // only the latter participates in implicit style lookup.
        if (&key == &StyleDescriptor && stylePrepared && !Style() && !pendingStyle) resolve_style(false);
        DependencyObject::local_write(key, clear);
    }
#elif defined(WINUI_XAML_VALUES_3)
    void FrameworkElement::context_changed()
    {
        auto owner = visual_parent().try_as<Element>();
        update(AllowFocusOnInteractionDescriptor, Source::Inherited,
            owner && !owner.AllowFocusOnInteraction() ? std::optional<Object>{ box_value(false) } : std::nullopt);
        update(DataContextDescriptor, Source::Inherited, owner ? std::optional<Object>{ owner.DataContext() } : std::nullopt);
        refresh_resources();
    }

    void FrameworkElement::replacing(Property const& key, Object const&, Object const& value)
    {
        if (&key == &StyleDescriptor && value) value.as<Xaml::Style>().Seal();
    }

    void FrameworkElement::replaced(Property const& key, Object const& old, Object const& value)
    {
        UIElement::replaced(key, old, value);
        if (&key == &DataContextDescriptor)
        {
            refresh_bindings();
            auto args = make<DataContextChangedEventArgs>(value);
            raise<winrt::Windows::Foundation::TypedEventHandler<Element, Xaml::DataContextChangedEventArgs>>(
                L"Microsoft.UI.Xaml.FrameworkElement.DataContextChanged", element(), args);
            for (auto& child : children()) node(child).context_changed();
        }
        if (&key == &AllowFocusOnInteractionDescriptor)
        {
            auto inherited = unbox_value<bool>(value) ? std::nullopt : std::optional<Object>{ value };
            for (auto const& child : children())
                if (auto target = child.try_as<Element>())
                    get_self<FrameworkElement>(target)->update(key, Source::Inherited, inherited);
        }
        if (&key == &RequestedThemeDescriptor) refresh_resources();
        if (&key == &ActualThemeDescriptor)
        {
            queue_event<winrt::Windows::Foundation::TypedEventHandler<Element, Object>>(
                L"Microsoft.UI.Xaml.FrameworkElement.ActualThemeChanged", element(), Object{ nullptr });
        }
        if (&key == &StyleDescriptor)
        {
            pendingStyle = parsingStyle && !IsLoaded();
            if (!pendingStyle) resolve_style(true);
        }
    }

    void FrameworkElement::set_parsed_style(Object const& value)
    {
        parsingStyle = true;
        try { SetValue(StyleProperty(), value); }
        catch (...) { parsingStyle = false; throw; }
        parsingStyle = false;
    }

    void FrameworkElement::prepare()
    {
        if ((!stylePrepared && root.get()) || pendingStyle)
        {
            stylePrepared = true;
            pendingStyle = false;
            resolve_style(true);
        }
    }

    void FrameworkElement::resolve_style(bool refresh)
    {
        auto style = Style();
        if (style || ReadLocalValue(StyleProperty()) != Xaml::DependencyProperty::UnsetValue())
        {
            auto previous = implicitStyle.get();
            implicitStyle.set(nullptr);
            if (previous || refresh || themedStyle) apply_style(style);
            return;
        }
        // An implicit style participates in effective values without setting
        // the Style DP or colliding with a string resource of the same name.
        auto key = box_value(TypeName{ get_class_name(element()), winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata });
        if (auto value = resource_key(key)) style = value->as<Xaml::Style>();
        if (!style)
        {
            if (auto control = element().try_as<Controls::Control>())
            {
                auto implementation = get_self<Controls::implementation::Control>(control);
                // Some controls still use native fallback visuals because their
                // packaged templates depend on missing XBF behavior.
                if (auto uri = implementation->DefaultStyleResourceUri(); uri &&
                    (control.try_as<Controls::NavigationView>() ||
                     control.try_as<Controls::NavigationViewItem>() ||
                     control.try_as<Controls::NavigationViewItemHeader>() ||
                     control.try_as<Controls::Primitives::NavigationViewItemPresenter>()))
                {
                    if (auto dictionary = Application::default_style_resources(uri))
                    {
                        auto themeKey = implementation->DefaultStyleKey();
                        if (!themeKey) themeKey = key;
                        auto source = get_self<ResourceDictionary>(dictionary)->find(themeKey, element());
                        // Control constructors commonly name their style with a string,
                        // while a XAML TargetType is stored as a TypeName key.
                        if (!source)
                            if (auto type = themeKey.try_as<hstring>())
                            {
                                themeKey = box_value(TypeName{ *type, winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata });
                                source = get_self<ResourceDictionary>(dictionary)->find(themeKey, element());
                            }
                        if (source)
                            style = get_self<ResourceDictionary>(source)->lookup_local(ResourceDictionary::Key::from(themeKey)).as<Xaml::Style>();
                    }
                }
            }
        }
        if (style == implicitStyle.get() && !refresh && !themedStyle) return;
        if (style) style.Seal();
        implicitStyle.set(style);
        apply_style(style);
    }

    void FrameworkElement::apply_style(Xaml::Style const& style)
    {
        std::map<Property const*, Object> next;
        themedStyle = false;
        for (auto current = style; current; current = current.BasedOn())
        {
            for (auto const& item : current.Setters())
            {
                auto setter = item.as<Xaml::Setter>();
                auto& key = descriptor(setter.Property());
                if (!key.writable || &key == &StyleDescriptor || !key.applies(self()))
                    throw hresult_invalid_argument(L"Invalid setter " + hstring(key.owner) + L"." + hstring(key.name));
                if (next.contains(&key)) continue;
                auto itemValue = get_self<Setter>(setter);
                auto const& theme = itemValue->themeKey;
                if (!theme.empty())
                {
                    themedStyle = true;
                    next.emplace(&key, converted_value(key.xbfProperty, resource(theme).value_or(itemValue->resolved_value()),
                        GetValue(property(key))));
                }
                else next.emplace(&key, itemValue->resolved_value());
            }
        }
        auto old = std::move(styled);
        styled.clear();
        for (auto& [key, value] : next) styled.insert(key);
        for (auto key : old) if (!next.contains(key)) update(*key, Source::Style, std::nullopt);
        for (auto& [key, value] : next) update(*key, Source::Style, value);
    }

    FrameworkElement::Dictionary FrameworkElement::Resources()
    {
        if (!resources.get()) resources.set(make<ResourceDictionary>());
        return resources.get();
    }

    void FrameworkElement::Resources(Dictionary const& value)
    {
        resources.set(value);
        refresh_resources();
    }

    void FrameworkElement::SetThemeResourceBinding(Identifier const& dp, hstring const& name)
    {
        auto& key = descriptor(dp);
        if (!key.writable || !key.applies(self()) || name.empty()) throw hresult_invalid_argument();
        if (auto previous = GetBindingExpression(dp))
        {
            get_self<Expr>(previous)->detach();
            bindings.erase(&key);
        }
        resource_keys[&key] = name;
        refresh_resources();
    }

    Xaml::ElementTheme FrameworkElement::DefaultActualTheme()
    {
        auto app = Application::Current();
        return app && app.RequestedTheme() == Xaml::ApplicationTheme::Dark ?
            Xaml::ElementTheme::Dark : Xaml::ElementTheme::Light;
    }

    std::optional<Object> FrameworkElement::resource(hstring const& name)
    {
        return resource_key(box_value(name));
    }

    std::optional<Object> FrameworkElement::resource_key(Object const& key)
    {
        auto name = ResourceDictionary::Key::from(key);
        std::optional<Object> value;
        auto resolve = [&](Dictionary const& dict)
        {
            if (auto found = get_self<ResourceDictionary>(dict)->find(key, element()))
                value = get_self<ResourceDictionary>(found)->lookup_local(name);
        };
        for (auto current = element(); !value && current; current = node(current).visual_parent().try_as<Element>())
            resolve(current.Resources());
        if (!value) if (auto app = Application::Current()) resolve(app.Resources());
        if (!value) if (auto system = Application::system_resources()) resolve(system);
        return value;
    }

    void FrameworkElement::refresh_resources()
    {
        auto theme = RequestedTheme();
        if (theme == Xaml::ElementTheme::Default)
        {
            auto owner = visual_parent().try_as<Element>();
            theme = owner ? owner.ActualTheme() : DefaultActualTheme();
        }
        update(ActualThemeDescriptor, Source::Inherited, box_value(theme));
        if ((stylePrepared || themedStyle) && !pendingStyle) resolve_style(false);
        std::vector<Expression> themed;
        for (auto& [_, entry] : bindings)
            if (!get_self<Data::implementation::Binding>(entry.get().ParentBinding())->themeSource.empty())
                themed.push_back(entry.get());
        for (auto& binding : themed) get_self<Expr>(binding)->refresh();

        auto keys = resource_keys;
        for (auto& [property, name] : keys)
        {
            auto value = resource(name);
            if (value) value = converted_value(property->xbfProperty, *value, ReadLocalValue(mux::runtime::property(*property)));
            if (auto entry = resource_keys.find(property); entry != resource_keys.end() && entry->second == name)
                update(*property, Source::Local, value);
        }
        // SetValue can run application code and reenter template expansion.
        auto targets = resourceTargets;
        for (auto& entry : targets)
        {
            if (auto target = entry.target.get())
            {
                auto dp = property(*entry.property);
                if (auto value = resource(entry.name))
                    target.SetValue(dp, converted_value(entry.property->xbfProperty, *value, target.ReadLocalValue(dp)));
                else target.ClearValue(dp);
            }
        }
        for (auto& child : children())
            if (auto fe = child.try_as<Element>()) get_self<FrameworkElement>(fe)->refresh_resources();
    }
#elif defined(WINUI_XAML_UIELEMENTLAYOUT_1)
    Xaml::TriggerCollection FrameworkElement::Triggers()
    {
        if (!triggers.get()) triggers.set(make<TriggerCollection>());
        return triggers.get();
    }

    void FrameworkElement::loaded(bool live, bool deferred)
    {
        if (live) pendingLoad = false;
        if (live && triggers.get())
        {
            for (auto const& trigger : triggers.get())
                if (auto onLoad = trigger.try_as<Xaml::EventTrigger>())
                {
                    auto id = onLoad.RoutedEvent();
                    if (id && get_self<RoutedEvent>(id)->name != L"Microsoft.UI.Xaml.FrameworkElement.Loaded") continue;
                    for (auto const& action : onLoad.Actions())
                        if (auto begin = action.try_as<Media::Animation::BeginStoryboard>())
                            if (auto story = begin.Storyboard())
                                get_self<Media::Animation::implementation::Storyboard>(story)->begin(element());
                }
        }
        auto args = make_self<RoutedEventArgs>();
        args->original.set(self());
        auto name = live ? L"Microsoft.UI.Xaml.FrameworkElement.Loaded" : L"Microsoft.UI.Xaml.FrameworkElement.Unloaded";
        if (deferred)
            queue_event<Xaml::RoutedEventHandler>(name, self(), args.as<Xaml::RoutedEventArgs>(),
                UI::Dispatching::DispatcherQueuePriority::High);
        else raise<Xaml::RoutedEventHandler>(name, self(), args.as<Xaml::RoutedEventArgs>());
    }

    Object FrameworkElement::FindName(hstring const& name)
    {
        if (name.empty()) return nullptr;
        auto scope = element();
        while (!get_self<FrameworkElement>(scope)->scopeRoot)
        {
            auto owner = node(scope).visual_parent().try_as<Element>();
            if (!owner) break;
            scope = owner;
        }
        return get_self<FrameworkElement>(scope)->find_in_scope(name);
    }

    Object FrameworkElement::find_in_scope(hstring const& name)
    {
        if (Name() == name) return self();
        if (auto entry = namedObjects.find(name); entry != namedObjects.end())
        {
            if (auto value = entry->second()) return value;
        }
        for (auto& child : children())
            if (auto fe = child.try_as<Element>())
            {
                auto item = get_self<FrameworkElement>(fe);
                if (!item->scopeRoot)
                    if (auto found = item->find_in_scope(name)) return found;
            }
        return nullptr;
    }
#elif defined(WINUI_XAML_UIELEMENTLAYOUT_2)
    Object FrameworkElement::initial(Property const& key) { return initial_dimension(*this, key); }

    Size FrameworkElement::measure_core(Size size)
    {
        return measure_box(*this, size, [this](Size value) { return overridable().MeasureOverride(value); });
    }

    void FrameworkElement::arrange_core(Rect const& rect)
    {
        if (groups.get())
        {
            auto owner = XamlRoot();
            VisualStateManager::evaluate(element(), owner ? owner.Size() : Size{ rect.Width, rect.Height });
        }
        auto previous = RenderSize();
        auto result = arrange_box(*this, rect, [this](Size value) { return overridable().ArrangeOverride(value); });
        if (previous != result)
        {
            auto args = make_self<SizeChangedEventArgs>(previous, result);
            args->original.set(self());
            raise<Xaml::SizeChangedEventHandler>(L"Microsoft.UI.Xaml.FrameworkElement.SizeChanged",
                self(), args.as<Xaml::SizeChangedEventArgs>());
        }
        raise<winrt::Windows::Foundation::EventHandler<Object>>(
            L"Microsoft.UI.Xaml.FrameworkElement.LayoutUpdated", self(), Object{ nullptr });
    }
#elif defined(WINUI_XAML_UIELEMENTLAYOUT_3)
    Size FrameworkElement::MeasureOverride(Size const& size)
    {
        auto m = inset();
        Size result{};
        auto w = float(m.Left + m.Right), h = float(m.Top + m.Bottom);
        for (auto const& child : children())
        {
            child.Measure({ std::max(0.f, size.Width - w), std::max(0.f, size.Height - h) });
            result.Width = std::max(result.Width, child.DesiredSize().Width);
            result.Height = std::max(result.Height, child.DesiredSize().Height);
        }
        return { result.Width + w, result.Height + h };
    }

    Size FrameworkElement::ArrangeOverride(Size const& size)
    {
        auto m = inset();
        for (auto& child : children())
            child.Arrange({ float(m.Left), float(m.Top), std::max(0.f, size.Width - float(m.Left + m.Right)),
                std::max(0.f, size.Height - float(m.Top + m.Bottom)) });
        return size;
    }
#elif defined(WINUI_XAML_VISUALSTATES)
    bool FrameworkElement::GoToElementStateCore(hstring const&, bool) { return false; }
#else
#include "FrameworkElement.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    FrameworkElement::Element FrameworkElement::element() { return get_strong().as<Element>(); }

    bool FrameworkElement::DefaultAllowFocusOnInteraction() { return true; }

    double FrameworkElement::DefaultWidth() { return NAN; }

    double FrameworkElement::DefaultHeight() { return NAN; }

    double FrameworkElement::DefaultMaxWidth() { return INFINITY; }

    double FrameworkElement::DefaultMaxHeight() { return INFINITY; }

    Xaml::HorizontalAlignment FrameworkElement::DefaultHorizontalAlignment() { return Xaml::HorizontalAlignment::Stretch; }

    Xaml::VerticalAlignment FrameworkElement::DefaultVerticalAlignment() { return Xaml::VerticalAlignment::Stretch; }

    bool FrameworkElement::IsLoaded() { return !pendingLoad && !!root.get(); }

    Xaml::DependencyObject FrameworkElement::Parent() { return root.get() ? visual_parent() : nullptr; }

    winrt::Windows::Foundation::Uri FrameworkElement::BaseUri() { tracking.check_thread(); return baseUri; }

    void FrameworkElement::InvalidateViewport() { InvalidateArrange(); }

    void FrameworkElement::OnApplyTemplate() {}

    bool FrameworkElement::go_to_state(hstring const& name, bool transitions) { return overridable().GoToElementStateCore(name, transitions); }

    Xaml::Thickness FrameworkElement::inset() { return {}; }
}
#endif
