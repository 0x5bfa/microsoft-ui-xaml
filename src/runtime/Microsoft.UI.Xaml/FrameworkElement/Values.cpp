// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DebugSettings/DebugSettings.h"
#include "runtime/Microsoft.UI.Xaml/Application/Application.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "runtime/Microsoft.UI.Xaml.Data/Binding/Binding.h"
#include "runtime/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.h"
#include "runtime/Microsoft.UI.Xaml/DataContextChangedEventArgs/DataContextChangedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "runtime/Microsoft.UI.Xaml.Markup/MarkupExtension/MarkupServices.h"
#include "runtime/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.h"
#include "runtime/Microsoft.UI.Xaml/Setter/Setter.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "runtime/Microsoft.UI.Xaml.Markup/XamlBindingHelper/XamlBindingHelper.h"
#include <cwctype>

namespace mux::runtime
{
    Identifier registered_property(Object const&, std::wstring_view);
    Identifier find_property(Object const& target, std::wstring_view name)
    {
        for (auto key : properties)
            if (!key->attached && key->name == name && key->applies(target)) return property(*key);
        return registered_property(target, name);
    }
}

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    using namespace mux::runtime;

    namespace collections = winrt::Windows::Foundation::Collections;
    using Items = collections::IVector<Object>;
    using Observable = collections::IObservableVector<Object>;
    using Map = collections::IMap<hstring, Object>;
    using ObservableMap = collections::IObservableMap<hstring, Object>;

    static TypeName binding_type(Identifier const& dp)
    {
        auto const& key = descriptor(dp);
        if (key.initial) return markup::target_member(dp).Type().UnderlyingType();
        // Dynamically registered properties have no entry in the XAML table.
        using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
        return { key.validate == &validate_value<int32_t> ? L"Int32" : L"Object", Kind::Primitive };
    }

    static Object binding_value(Identifier const& dp, Object const& value, Object const& previous)
    {
        auto const& key = descriptor(dp);
        try
        {
            // Keep the DP-specific conversions (e.g. pixels to GridLength)
            // and the identity of assignable objects, including collection views.
            auto converted = converted_value(key.xbfProperty, value, previous);
            key.validate(converted);
            return converted;
        }
        catch (hresult_error const& error)
        {
            if (error.code() != E_INVALIDARG && error.code() != E_NOINTERFACE &&
                error.code() != TYPE_E_TYPEMISMATCH) throw;
        }
        if (!value) return unset_value();
        try
        {
            auto converted = Markup::implementation::XamlBindingHelper::ConvertValue(binding_type(dp), value);
            key.validate(converted);
            return converted;
        }
        catch (hresult_invalid_argument const&) { return unset_value(); }
    }

    BindingExpression::Value BindingExpression::Subscription::read()
    {
        auto owner = current();
        if (!owner) return unset_value();
        if (dp) return owner.as<Source>().GetValue(dp);
        if (collection == Collection::Vector)
        {
            auto items = owner.as<Items>();
            auto i = unbox_value<uint32_t>(index);
            return i < items.Size() ? items.GetAt(i) : unset_value();
        }
        if (collection == Collection::Map)
        {
            auto map = owner.as<Map>();
            auto key = unbox_value<hstring>(index);
            return map.HasKey(key) ? map.Lookup(key) : unset_value();
        }
        auto property = member.get();
        return index ? property.GetIndexedValue(owner, index) : property.GetValue(owner);
    }

    void BindingExpression::Subscription::write(Value const& value)
    {
        auto owner = current();
        if (!owner) return;
        if (dp) owner.as<Source>().SetValue(dp, value);
        else if (collection == Collection::Vector) owner.as<Items>().SetAt(unbox_value<uint32_t>(index), value);
        else if (collection == Collection::Map) owner.as<Map>().Insert(unbox_value<hstring>(index), value);
        else if (auto property = member.get(); property.CanWrite())
        {
            if (index) property.SetIndexedValue(owner, value, index);
            else property.SetValue(owner, value);
        }
    }

    void BindingExpression::Subscription::disconnect()
    {
        if (!token) return;
        auto owner = current();
        if (!owner) return;
        if (dp) owner.as<Source>().UnregisterPropertyChangedCallback(dp, token.value);
        else if (collection == Collection::Vector) owner.as<Observable>().VectorChanged(token);
        else if (collection == Collection::Map) owner.as<ObservableMap>().MapChanged(token);
        else if (currency) owner.as<Data::ICollectionView>().CurrentChanged(token);
        else owner.as<Data::INotifyPropertyChanged>().PropertyChanged(token);
    }

    BindingExpression::~BindingExpression() { disconnect(); }
    void BindingExpression::disconnect() noexcept
    {
        resolved = false;
        for (auto& s : subscriptions)
        {
            try { s->disconnect(); }
            catch (hresult_error const&) { /* The source apartment has closed. */ }
        }
        subscriptions.clear();
    }

    // Leave the prefix subscribed when a later segment is missing. A null intermediate
    // or an empty collection may become usable on a subsequent change notification.
    bool BindingExpression::step(Value& value, std::wstring_view& path, bool observe)
    {
        if (!value || value == unset_value()) return false;
        auto entry = std::make_unique<Subscription>(tracking);
        if (auto element = relative.get(); element && element == value) entry->relative = element;
        else entry->source.set(value);
        auto& part = *entry;
        auto weak = public_weak<BindingExpression>();
        auto refresh = [weak](auto const&, auto const&) { if (auto self = weak.get()) self->refresh(); };
        std::wstring_view name;
        if (path.front() == L'(')
        {
            auto end = path.find(L')');
            if (end == path.npos || !value.try_as<Source>()) return false;
            auto qualified = path.substr(1, end - 1);
            auto separator = qualified.rfind(L'.');
            if (separator == qualified.npos || !separator || separator + 1 == qualified.size()) return false;
            part.dp = find_attached_property(value, qualified.substr(0, separator), qualified.substr(separator + 1));
            if (!part.dp) return false;
            path.remove_prefix(end + 1);
            if (!path.empty() && path.front() != L'.' && path.front() != L'[') return false;
        }
        else
        {
            name = path.substr(0, path.find_first_of(L".["));
            path.remove_prefix(name.size());
        }
        // Fall through to the current item only for members the view does
        // not expose. A factory view need not implement ICustomPropertyProvider.
        if (auto view = value.try_as<Data::ICollectionView>(); view && !name.empty())
        {
            bool current = name == L"CurrentItem";
            bool own = current || name == L"CurrentPosition" || name == L"IsCurrentBeforeFirst" ||
                name == L"IsCurrentAfterLast" || name == L"CollectionGroups" || name == L"HasMoreItems";
            auto provider = value.try_as<Data::ICustomPropertyProvider>();
            if (own || ((!provider || !provider.GetCustomProperty(hstring(name))) &&
                (!value.try_as<Source>() || !find_property(value, name))))
            {
                auto prefix = std::make_unique<Subscription>(tracking);
                prefix->source.set(view);
                prefix->viewPrefix = true;
                if (observe)
                {
                    auto notifier = view.try_as<Data::INotifyPropertyChanged>();
                    if (!own || current || !notifier)
                    {
                        prefix->currency = true;
                        prefix->token = view.CurrentChanged(refresh);
                    }
                    else prefix->token = notifier.PropertyChanged([refresh, key = hstring(name)](
                        auto const& sender, Data::PropertyChangedEventArgs const& args)
                    {
                        if (!args || args.PropertyName().empty() || args.PropertyName() == key) refresh(sender, args);
                    });
                }
                subscriptions.push_back(std::move(prefix));
                if (!own || current) value = view.CurrentItem();
                else if (name == L"CollectionGroups") value = view.CollectionGroups();
                else if (name == L"CurrentPosition") value = box_value(view.CurrentPosition());
                else if (name == L"IsCurrentBeforeFirst") value = box_value(view.IsCurrentBeforeFirst());
                else if (name == L"IsCurrentAfterLast") value = box_value(view.IsCurrentAfterLast());
                else value = box_value(view.HasMoreItems());
                if (own)
                {
                    if (path.starts_with(L"."))
                    {
                        path.remove_prefix(1);
                        if (path.empty() || path.starts_with(L".")) return false;
                    }
                    return true;
                }
                if (!value || value == unset_value()) return false;
                part.relative = {};
                part.source.set(value);
            }
        }
        if (!name.empty() && value.try_as<Source>()) part.dp = find_property(value, name);
        std::wstring_view mapKey = name;
        size_t mapIndexEnd = path.npos;
        if (name.empty() && path.starts_with(L"["))
        {
            auto end = path.find(L']');
            if (end != path.npos)
            {
                auto key = path.substr(1, end - 1);
                if (key.empty() || !std::all_of(key.begin(), key.end(), [](wchar_t ch) { return std::iswdigit(ch) != 0; }))
                {
                    mapKey = key;
                    mapIndexEnd = end;
                }
            }
        }
        if (part.dp)
        {
            if (observe) part.token.value = value.as<Source>().RegisterPropertyChangedCallback(part.dp, refresh);
        }
        else if ((!mapKey.empty() || mapIndexEnd != path.npos) && value.try_as<Map>())
        {
            auto key = hstring(mapKey);
            part.collection = Subscription::Collection::Map;
            part.index = box_value(key);
            if (mapIndexEnd != path.npos)
            {
                path.remove_prefix(mapIndexEnd + 1);
                if (!path.empty() && path.front() != L'.' && path.front() != L'[') return false;
            }
            if (observe)
                if (auto map = value.try_as<ObservableMap>())
                    part.token = map.MapChanged([refresh, key](auto const& sender, auto const& args)
                    {
                        if (args && args.Key() == key) refresh(sender, args);
                    });
        }
        else if (name.empty() && path.starts_with(L"[") && value.try_as<Items>())
        {
            auto end = path.find(L']');
            if (end == path.npos || end < 2) return false;
            uint64_t index{};
            for (auto ch : path.substr(1, end - 1))
            {
                if (ch < L'0' || ch > L'9') return false;
                index = index * 10 + (ch - L'0');
                if (index > UINT32_MAX) return false;
            }
            part.collection = Subscription::Collection::Vector;
            part.index = box_value(uint32_t(index));
            path.remove_prefix(end + 1);
            if (observe)
                if (auto items = value.try_as<Observable>()) part.token = items.VectorChanged(refresh);
        }
        else
        {
            auto provider = value.try_as<Data::ICustomPropertyProvider>();
            if (!provider) return false;
            auto property = name.empty() ? Data::ICustomProperty{ nullptr } : provider.GetCustomProperty(hstring(name));
            if (!property && path.starts_with(L"["))
            {
                auto end = path.find(L']');
                if (end == path.npos || end < 2) return false;
                auto text = path.substr(1, end - 1);
                using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
                if (text.find_first_not_of(L"0123456789") == text.npos)
                {
                    uint64_t number{};
                    for (auto ch : text)
                    {
                        number = number * 10 + (ch - L'0');
                        if (number > INT32_MAX) return false;
                    }
                    property = provider.GetIndexedProperty(hstring(name), { L"Int32", Kind::Primitive });
                    part.index = box_value(int32_t(number));
                }
                if (!property)
                {
                    property = provider.GetIndexedProperty(hstring(name), { L"String", Kind::Primitive });
                    part.index = box_value(hstring(text));
                }
                path.remove_prefix(end + 1);
            }
            if (!property || !property.CanRead()) return false;
            part.member.set(property);
            if (observe)
                if (auto notifier = value.try_as<Data::INotifyPropertyChanged>())
                {
                    part.token = notifier.PropertyChanged([weak, key = hstring(name), indexed = bool(part.index)](
                        auto const&, Data::PropertyChangedEventArgs const& args)
                    {
                        auto name = args ? args.PropertyName() : hstring{};
                        if (name.empty() || name == key || (indexed && name == L"Item[]"))
                            if (auto self = weak.get()) self->refresh();
                    });
                }
        }
        subscriptions.push_back(std::move(entry));
        value = part.read();
        if (path.starts_with(L"."))
        {
            path.remove_prefix(1);
            if (path.empty() || path.starts_with(L".")) return false;
        }
        return value != unset_value();
    }

    BindingExpression::Value BindingExpression::evaluate(Value value, std::wstring_view path)
    {
        if (path.empty() || path == L".") return value;
        auto reader = make_self<BindingExpression>(nullptr, nullptr, nullptr, nullptr);
        while (!path.empty())
            if (!reader->step(value, path, false)) return nullptr;
        return value;
    }

    void BindingExpression::refresh()
    {
        auto owner = target.get();
        if (!owner || busy) return;
        busy = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ busy };
        sourceUpdatePending = false;
        disconnect();
        auto binding = definition.get();
        auto data = get_self<Binding>(binding);
        Value value{ nullptr };
        auto source = binding.RelativeSource();
        auto mode = source ? source.Mode() : Data::RelativeSourceMode::None;
        relative = {};
        if (mode != Data::RelativeSourceMode::None)
        {
            Source element = mode == Data::RelativeSourceMode::Self ? owner : templatedParent.get();
            relative = element;
            value = element;
            item.set(nullptr);
        }
        else
        {
            auto element = owner.try_as<Element>();
            if (!data->themeSource.empty() && element)
                value = get_self<Xaml::implementation::FrameworkElement>(element)->resource(data->themeSource).value_or(nullptr);
            else if (data->hasSource) value = binding.Source();
            else if (element) value = binding.ElementName().empty() ? element.DataContext() : element.FindName(binding.ElementName());
            value = resolve_collection_source(value, binding.Mode() != Data::BindingMode::OneTime);
            item.set(value);
        }
        auto path = binding.Path() ? binding.Path().Path() : hstring{};
        std::wstring_view remaining{ path };
        bool found = true;
        if (remaining != L".")
            while (found && !remaining.empty())
                found = step(value, remaining, binding.Mode() != Data::BindingMode::OneTime);
        resolved = found && !subscriptions.empty() && !subscriptions.back()->viewPrefix;
        auto converter = binding.Converter();
        if (found && converter)
            value = converter.Convert(value, binding_type(dp), binding.ConverterParameter(), binding.ConverterLanguage());
        if (found && !value && data->hasTargetNullValue) value = binding.TargetNullValue();
        auto previous = owner.ReadLocalValue(dp);
        if (found && value != unset_value())
            value = converter ? converted_value(descriptor(dp).xbfProperty, value, previous) : binding_value(dp, value, previous);
        if (!found || value == unset_value())
        {
            Xaml::implementation::DebugSettings::binding_failed(path, descriptor(dp).name);
            value = data->hasFallbackValue ? binding_value(dp, binding.FallbackValue(), previous) : unset_value();
            if (value == unset_value()) { owner.ClearValue(dp); return; }
        }
        owner.SetValue(dp, value);
    }

    void BindingExpression::configure_source_trigger(Source const& owner)
    {
        using Trigger = Data::UpdateSourceTrigger;
        sourceTrigger = definition.get().UpdateSourceTrigger();
        auto const& key = descriptor(dp);
        if (sourceTrigger == Trigger::Default && key.owner == L"Microsoft.UI.Xaml.Controls.TextBox" && key.name == L"Text")
            sourceTrigger = Trigger::LostFocus;
        if (sourceTrigger != Trigger::LostFocus) return;

        auto element = owner.try_as<Xaml::UIElement>();
        if (!element) throw hresult_error(E_FAIL);
        lostFocus = element.LostFocus(auto_revoke, [weak = public_weak<BindingExpression>()]
            (auto const& sender, Xaml::RoutedEventArgs const& args)
        {
            if (!args || args.OriginalSource() != sender) return;
            if (auto self = weak.get(); self && self->sourceUpdatePending) self->UpdateSource();
        });
    }

    void BindingExpression::target_changed()
    {
        using Trigger = Data::UpdateSourceTrigger;
        if (sourceTrigger == Trigger::LostFocus) sourceUpdatePending = true;
        else if (sourceTrigger != Trigger::Explicit) UpdateSource();
    }

    void BindingExpression::UpdateSource()
    {
        auto binding = definition.get();
        if (busy || !resolved || binding.Mode() != Data::BindingMode::TwoWay) return;
        auto owner = target.get();
        if (!owner) return;
        sourceUpdatePending = false;
        busy = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ busy };
        auto value = owner.GetValue(dp);
        auto sourceDp = subscriptions.back()->dp;
        auto member = subscriptions.back()->member.get();
        if (auto converter = binding.Converter())
        {
            auto type = sourceDp ? binding_type(sourceDp) : member ? member.Type() : TypeName{};
            if (subscriptions.back()->collection == Subscription::Collection::Map)
                type = { L"Object", winrt::Windows::UI::Xaml::Interop::TypeKind::Primitive };
            value = converter.ConvertBack(value, type, binding.ConverterParameter(), binding.ConverterLanguage());
        }
        else if (sourceDp) value = binding_value(sourceDp, value, nullptr);
        else if (value && member && member.CanWrite() && !member.Type().Name.empty())
        {
            try { value = Markup::implementation::XamlBindingHelper::ConvertValue(member.Type(), value); }
            catch (hresult_invalid_argument const&) { return; }
        }
        if (value != unset_value() && resolved) subscriptions.back()->write(value);
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;
    using Expr = Data::implementation::BindingExpression;

    void FrameworkElement::SetBinding(Identifier const& dp, Data::BindingBase const& value)
    {
        bind(dp, value, templatedParent.get());
        resource_keys.erase(&descriptor(dp));
    }

    void DependencyObject::bind(Identifier const& dp, Data::BindingBase const& value, Xaml::FrameworkElement const& parent)
    {
        tracking.check_thread();
        auto& key = descriptor(dp);
        auto binding = value.as<Data::Binding>();
        auto owner = get_strong().as<Xaml::DependencyObject>();
        if (!binding || !key.writable || !key.applies(owner)) throw hresult_invalid_argument();
        auto expr = make_self<Expr>(owner, dp, binding, parent);
        expr->configure_source_trigger(owner);
        get_self<Data::implementation::Binding>(binding)->freeze();
        if (auto previous = GetBindingExpression(dp)) get_self<Expr>(previous)->detach();
        bindings.try_emplace(&key, tracking).first->second.set(expr.as<Expression>());
        expr->refresh();
    }

    DependencyObject::Expression DependencyObject::GetBindingExpression(Identifier const& dp)
    {
        auto it = bindings.find(&descriptor(dp));
        return it == bindings.end() ? nullptr : it->second.get();
    }

    void FrameworkElement::local_write(Property const& key, bool clear)
    {
        resource_keys.erase(&key);
        // A local null and an unset Style have the same projected value but
        // only the latter participates in implicit style lookup.
        if (&key == &StyleDescriptor && stylePrepared && !Style() && !pendingStyle) resolve_style(false);
        DependencyObject::local_write(key, clear);
    }

    void DependencyObject::local_write(Property const& key, bool clear)
    {
        auto it = bindings.find(&key);
        if (it == bindings.end()) return;
        auto expression = it->second.get();
        auto impl = get_self<Expr>(expression);
        if (impl->busy) return;
        auto binding = expression.ParentBinding();
        if (!clear && binding.Mode() == Data::BindingMode::TwoWay)
        {
            impl->target_changed();
            return;
        }
        impl->detach();
        bindings.erase(it);
    }

    void DependencyObject::refresh_bindings()
    {
        std::vector<Expression> current;
        for (auto& [key, entry] : bindings) current.push_back(entry.get());
        for (auto& item : current)
            if (!get_self<Data::implementation::Binding>(item.ParentBinding())->hasSource) get_self<Expr>(item)->refresh();
    }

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

    ResourceDictionary::List ResourceDictionary::MergedDictionaries()
    {
        if (!merged)
        {
            auto list = single_threaded_observable_vector<Xaml::ResourceDictionary>();
            list.VectorChanged([weak = public_weak<ResourceDictionary>()](auto const&, auto const&)
            {
                if (auto self = weak.get()) self->refresh();
            });
            merged = list.as<List>();
        }
        return merged;
    }

    ResourceDictionary::Map ResourceDictionary::ThemeDictionaries()
    {
        // Boxed string keys must compare by value, even across ABI calls.
        if (!themes.get())
        {
            auto map = make_self<ResourceDictionary>();
            map->themeMap = true;
            map->watchers = watchers;
            themes.set(map.as<Xaml::ResourceDictionary>());
        }
        return themes.get().as<Map>();
    }

    void ResourceDictionary::watch(Xaml::FrameworkElement const& value)
    {
        for (auto& w : watchers) if (w.get() == value) return;
        watchers.emplace_back(value);
    }

    void ResourceDictionary::refresh()
    {
        if (loading) return;
        std::erase_if(watchers, [](auto& w) { return !w.get(); });
        auto copy = watchers;
        for (auto& w : copy) if (auto fe = w.get()) get_self<FrameworkElement>(fe)->refresh_resources();
    }

    bool ResourceDictionary::store_item(Key const& name, Object const& value)
    {
        auto old = items.find(name);
        auto previous = old == items.end() ? Object{ nullptr } : old->second.get();
        auto visual = value.try_as<Xaml::UIElement>();
        if (visual && previous != value && (visual.XamlRoot() || UIElement::node(visual).association.get()))
            throw hresult_error(HRESULT(0x800F1000), L"Element already has an owner"); // E_NER_INVALID_OPERATION

        auto [entry, added] = items.try_emplace(name, tracking);
        try { entry->second.set(value); }
        catch (...) { if (added) items.erase(entry); throw; }
        if (previous != value)
        {
            if (auto child = previous.try_as<Xaml::UIElement>()) UIElement::node(child).association = {};
            if (visual) UIElement::node(visual).association = get_strong().as<Xaml::DependencyObject>();
        }
        return deferred.erase(name) != 0 || !added;
    }

    bool ResourceDictionary::Insert(Object const& key, Object const& value)
    {
        bool replaced = store_item(Key::from(key), value);
        refresh();
        return replaced;
    }

    void ResourceDictionary::Remove(Object const& key)
    {
        auto name = Key::from(key);
        if (auto entry = items.find(name); entry != items.end())
        {
            if (auto child = entry->second.get().try_as<Xaml::UIElement>()) UIElement::node(child).association = {};
            items.erase(entry);
        }
        else if (!deferred.erase(name)) throw hresult_out_of_bounds();
        refresh();
    }

    void ResourceDictionary::Clear()
    {
        for (auto& [name, item] : items)
            if (auto child = item.get().try_as<Xaml::UIElement>()) UIElement::node(child).association = {};
        items.clear();
        deferred.clear();
        refresh();
    }

    Xaml::ResourceDictionary ResourceDictionary::find(Object const& key, Xaml::FrameworkElement const& target)
    {
        auto name = Key::from(key);
        auto theme = target ? target.ActualTheme() : Xaml::ElementTheme::Default;
        if (theme == Xaml::ElementTheme::Default) theme = FrameworkElement::DefaultActualTheme();
        HIGHCONTRASTW contrast{ sizeof(HIGHCONTRASTW) };
        bool highContrast = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
            (contrast.dwFlags & HCF_HIGHCONTRASTON);
        std::set<ResourceDictionary*> visited;
        auto search = [&](auto&& search, Xaml::ResourceDictionary const& value) -> Xaml::ResourceDictionary
        {
            auto dict = get_self<ResourceDictionary>(value);
            if (!visited.insert(dict).second) return nullptr;
            if (target) dict->watch(target);
            if (dict->items.contains(name) || dict->deferred.contains(name)) return value;
            for (auto i = dict->merged ? dict->merged.Size() : 0; i > 0; --i)
                if (auto found = search(search, dict->merged.GetAt(i - 1))) return found;
            if (auto map = dict->themes.get())
            {
                auto entries = get_self<ResourceDictionary>(map);
                if (target) entries->watch(target);
                auto branch = [&](hstring const& key) -> Xaml::ResourceDictionary
                {
                    if (!entries->items.contains(key) && !entries->deferred.contains(key)) return nullptr;
                    return entries->lookup_local(key).try_as<Xaml::ResourceDictionary>();
                };
                bool light = theme == Xaml::ElementTheme::Light;
                Xaml::ResourceDictionary selected{ nullptr };
                if (highContrast)
                {
                    selected = branch(light ? L"HighContrastWhite" : L"HighContrastBlack");
                    if (!selected) selected = branch(L"HighContrast");
                }
                if (!selected) selected = branch(light ? L"Light" : L"Dark");
                if (!selected) selected = branch(L"Default");
                if (selected) return search(search, selected);
            }
            return nullptr;
        };
        return search(search, get_strong().as<Xaml::ResourceDictionary>());
    }

    bool ResourceDictionary::HasKey(Object const& key)
    {
        if (find(key)) return true;
        auto system = Application::system_resources();
        return system && !!get_self<ResourceDictionary>(system)->find(key);
    }

    Object ResourceDictionary::Lookup(Object const& key)
    {
        auto dict = find(key);
        if (!dict) if (auto system = Application::system_resources()) dict = get_self<ResourceDictionary>(system)->find(key);
        if (!dict) throw hresult_error(E_FAIL);
        return get_self<ResourceDictionary>(dict)->lookup_local(Key::from(key));
    }

    Object ResourceDictionary::lookup_local(Key name)
    {
        if (auto it = items.find(name); it != items.end()) return it->second.get();
        if (auto it = deferred.find(name); it != deferred.end())
        {
            auto create = it->second;
            if (!realizing.insert(name).second) throw hresult_invalid_argument(L"Circular XBF resource");
            struct Reset
            {
                std::set<Key>& active;
                Key const& key;
                ~Reset() { active.erase(key); }
            } reset{ realizing, name };
            auto value = create(get_strong().as<Xaml::ResourceDictionary>());
            if (auto existing = items.find(name); existing != items.end()) return existing->second.get();
            if (deferred.contains(name)) store_item(name, value);
            return value;
        }
        throw hresult_out_of_bounds();
    }

    void ResourceDictionary::Source(Uri const& value)
    {
        if (loading) throw hresult_illegal_method_call();
        auto branches = themes.get();
        auto map = branches ? get_self<ResourceDictionary>(branches) : nullptr;
        auto reset = [&]
        {
            loading = false;
            if (map) map->loading = false;
            refresh();
        };
        loading = true;
        try
        {
            if (map)
            {
                map->loading = true;
                map->Clear();
            }
            if (merged) merged.Clear();
            Clear();
            source = nullptr;
            if (value) Xaml::Application::LoadComponent(get_strong().as<Object>(), value);
            source = value;
        }
        catch (...) { reset(); throw; }
        reset();
    }
}
