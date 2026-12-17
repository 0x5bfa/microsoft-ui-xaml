// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_VALUES_1)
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
#elif defined(WINUI_XAML_VALUES_2)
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
#else
#include "Data.BindingExpression.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    BindingExpression::BindingExpression(Source const& owner, Identifier const& property, Data::Binding const& binding,
            Element const& parent) : target(owner), templatedParent(parent), dp(property) { definition.set(binding); }

    BindingExpression::Value BindingExpression::DataItem()
    {
            if (auto source = relative.get()) return source;
            return item.get();
        }

    Data::Binding BindingExpression::ParentBinding() { return definition.get(); }

    void BindingExpression::detach() noexcept { lostFocus.revoke(); disconnect(); target = {}; }

    BindingExpression::Value BindingExpression::resolve_collection_source(Value const& value, bool observe)
    {
            auto source = value.try_as<Data::CollectionViewSource>();
            if (!source) return value;
            if (observe)
            {
                auto entry = std::make_unique<Subscription>(tracking);
                entry->source.set(source);
                entry->viewPrefix = true;
                entry->dp = Data::CollectionViewSource::ViewProperty();
                entry->token.value = source.RegisterPropertyChangedCallback(entry->dp,
                    [weak = public_weak<BindingExpression>()](auto const&, auto const&)
                    {
                        if (auto self = weak.get()) self->refresh();
                    });
                subscriptions.push_back(std::move(entry));
            }
            return source.View();
        }
}
#endif
