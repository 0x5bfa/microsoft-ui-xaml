// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Storyboard/Storyboard.mux.h"
#include "runtime/Microsoft.UI.Xaml/StateTriggerBase/StateTriggerBase.mux.h"
#include "runtime/Microsoft.UI.Xaml/TargetPropertyPath/TargetPropertyPath.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateChangedEventArgs/VisualStateChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.mux.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Markup/XamlReader/Syntax.h"
#include <sstream>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;
    using Manager = VisualStateManager;

    Manager::Groups Manager::GetVisualStateGroups(Element const& element)
    {
        if (!element) throw hresult_invalid_argument();
        auto& groups = get_self<FrameworkElement>(element)->groups;
        if (!groups.get()) groups.set(make<ObjectVector<Group>>());
        return groups.get();
    }

    void Manager::evaluate(Element const& root, Size size)
    {
        auto host = get_self<FrameworkElement>(root);
        auto groups = host->groups.get();
        if (!groups) return;
        auto control = host->templatedParent.get().try_as<Control>();
        if (!control) control = root.try_as<Control>();
        for (auto const& group : groups)
        {
            auto data = get_self<VisualStateGroup>(group);
            State selected{ nullptr };
            // Extensible triggers take precedence. Adaptive matches are ranked
            // by minimum width, then height, then declaration order.
            std::pair<double, double> best{ -1, -1 };
            for (auto const& state : group.States())
            {
                auto triggers = get_self<VisualState>(state)->triggers.get();
                if (!triggers) continue;
                for (auto const& trigger : triggers)
                {
                    auto source = get_self<StateTriggerBase>(trigger);
                    source->observe(root);
                    std::pair<double, double> score{ INFINITY, INFINITY };
                    if (auto adaptive = trigger.try_as<Xaml::AdaptiveTrigger>())
                    {
                        score = { adaptive.MinWindowWidth(), adaptive.MinWindowHeight() };
                        if (size.Width < score.first || size.Height < score.second) continue;
                    }
                    else if (auto simple = trigger.try_as<Xaml::StateTrigger>())
                    {
                        if (!simple.IsActive()) continue;
                    }
                    else if (!source->active) continue;
                    if (score <= best) continue;
                    best = score;
                    selected = state;
                }
            }
            if (!selected && !data->triggered) continue;
            bool transition = data->triggered;
            data->triggered = !!selected;
            if (data->CurrentState() == selected) continue;
            if (auto custom = GetCustomVisualStateManager(root); custom && selected && control)
                get_self<Manager>(custom)->overridable().GoToStateCore(control, root, selected.Name(), group, selected, transition);
            else
                make_self<Manager>()->GoToStateCore(control, root, {}, group, selected, transition);
        }
    }

    bool FrameworkElement::GoToElementStateCore(hstring const&, bool) { return false; }

    bool Manager::GoToState(Control const& control, hstring const& name, bool transitions)
    {
        if (!control) throw hresult_invalid_argument();
        return get_self<FrameworkElement>(control.as<Xaml::FrameworkElement>())->go_to_state(name, transitions);
    }

    bool Manager::change(Control const& control, Element const& root, hstring const& name, bool transitions)
    {
        auto list = get_self<FrameworkElement>(root)->groups.get();
        if (!list) return false;
        for (auto const& group : list)
            for (auto const& state : group.States())
                if (state.Name() == name)
                {
                    auto manager = GetCustomVisualStateManager(root);
                    if (manager) return get_self<Manager>(manager)->overridable().GoToStateCore(
                        control, root, name, group, state, transitions);
                    return make_self<Manager>()->GoToStateCore(control, root, name, group, state, transitions);
                }
        return false;
    }

    static void notify_state(Manager::Group const& group, Manager::State const& before, Manager::State const& after,
        Manager::Control const& control, std::wstring_view event)
    {
        auto args = make_self<VisualStateChangedEventArgs>();
        args->previous.set(before);
        args->next.set(after);
        args->owner.set(control);
        get_self<VisualStateGroup>(group)->queue_event<Xaml::VisualStateChangedEventHandler>(
            event, group, args.as<Xaml::VisualStateChangedEventArgs>());
    }

    void Manager::RaiseCurrentStateChanging(Group const& group, State const& before, State const& after, Control const& control)
    {
        notify_state(group, before, after, control, L"Microsoft.UI.Xaml.VisualStateGroup.CurrentStateChanging");
    }

    void Manager::RaiseCurrentStateChanged(Group const& group, State const& before, State const& after, Control const& control)
    {
        notify_state(group, before, after, control, L"Microsoft.UI.Xaml.VisualStateGroup.CurrentStateChanged");
    }

    static Object literal(Property const& key, hstring const& text)
    {
        if (&key == &UIElement::VisibilityDescriptor)
        {
            if (text == L"Visible") return box_value(Xaml::Visibility::Visible);
            if (text == L"Collapsed") return box_value(Xaml::Visibility::Collapsed);
        }
        if (&key == &FrameworkElement::HorizontalAlignmentDescriptor)
        {
            if (text == L"Left") return box_value(Xaml::HorizontalAlignment::Left);
            if (text == L"Center") return box_value(Xaml::HorizontalAlignment::Center);
            if (text == L"Right") return box_value(Xaml::HorizontalAlignment::Right);
            if (text == L"Stretch") return box_value(Xaml::HorizontalAlignment::Stretch);
        }
        if (key.validate == &validate_value<int32_t>)
        {
            std::wistringstream input{ std::wstring(text) };
            input.imbue(std::locale::classic());
            int32_t value{};
            if (!(input >> value)) throw hresult_invalid_argument();
            input >> std::ws;
            if (!input.eof()) throw hresult_invalid_argument();
            return box_value(value);
        }
        if (key.validate == &validate_value<GridLength>)
            return markup::syntax::literal(markup::syntax::type_name(hstring(name_of<GridLength>())), text);
        if (key.validate == &validate_value<double>)
        {
            std::wistringstream input{ std::wstring(text) };
            input.imbue(std::locale::classic());
            double value{};
            if (!(input >> value)) throw hresult_invalid_argument();
            input >> std::ws;
            if (!input.eof()) throw hresult_invalid_argument();
            return box_value(value);
        }
        if (key.validate == &validate_value<Thickness>)
        {
            std::wistringstream input{ std::wstring(text) };
            input.imbue(std::locale::classic());
            Thickness t{};
            wchar_t a{}, b{}, c{};
            if (!(input >> t.Left >> a >> t.Top >> b >> t.Right >> c >> t.Bottom) ||
                a != L',' || b != L',' || c != L',') throw hresult_invalid_argument();
            input >> std::ws;
            if (!input.eof()) throw hresult_invalid_argument();
            return box_value(t);
        }
        if (text == L"Transparent" && key.validate == &validate_value<Media::Brush>)
            return Media::SolidColorBrush(winrt::Windows::UI::Color{ 0, 255, 255, 255 });
        return box_value(text);
    }

    bool Manager::GoToStateCore(Control const& control, Element const& root, hstring const&, Group const& group,
        State const& state, bool transitions)
    {
        if (!root || !group) throw hresult_invalid_argument();
        auto data = get_self<VisualStateGroup>(group);
        auto before = data->CurrentState();
        if (before == state) return true;

        struct Update { Xaml::DependencyObject target; Property const* key; Object value; bool deferred; };
        std::vector<Update> updates;
        auto empty = state ? com_ptr<VisualState>{} : make_self<VisualState>();
        auto next = state ? get_self<VisualState>(state) : empty.get();
        if (next->readStoryboard)
        {
            auto count = next->changes.size();
            try { next->readStoryboard(*next, control); }
            catch (...) { next->changes.resize(count); throw; }
            next->readStoryboard = {};
        }
        if (auto setters = next->setters.get())
            for (auto const& entry : setters)
            {
                auto setter = entry.as<Xaml::Setter>();
                auto dp = setter.Property();
                auto target = root.as<Xaml::DependencyObject>();
                if (auto path = setter.Target())
                {
                    auto object = path.Target();
                    if (object)
                    {
                        target = object.try_as<Xaml::DependencyObject>();
                        if (!target) target = root.FindName(unbox_value<hstring>(object)).try_as<Xaml::DependencyObject>();
                    }
                    auto id = get_self<TargetPropertyPath>(path)->property;
                    if (id) dp = id;
                    else if (auto propertyPath = path.Path())
                    {
                        auto text = propertyPath.Path();
                        std::wstring_view name = text;
                        if (auto split = name.find(L'.'); !object && !name.starts_with(L'(') && split != name.npos)
                        {
                            target = root.FindName(hstring(name.substr(0, split))).try_as<Xaml::DependencyObject>();
                            name.remove_prefix(split + 1);
                        }
                        if (name.starts_with(L'(') && name.ends_with(L')'))
                        {
                            name.remove_prefix(1);
                            name.remove_suffix(1);
                            name.remove_prefix(name.find(L':') + 1);
                            auto split = name.rfind(L'.');
                            for (auto key : properties)
                                if (key->name == name.substr(split + 1) &&
                                    key->owner.substr(key->owner.rfind(L'.') + 1) == name.substr(0, split)) dp = property(*key);
                        }
                        else if (target) dp = find_property(target, name);
                    }
                }
                if (!target || !dp) throw hresult_invalid_argument(L"Invalid visual state setter target");
                auto& key = descriptor(dp);
                auto value = converted_value(key.xbfProperty, setter.Value());
                key.validate(value);
                updates.push_back({ target, &key, value, !!before });
            }
        for (auto const& change : next->changes)
        {
            auto target = root.FindName(change.target).try_as<Xaml::DependencyObject>();
            if (!target) throw hresult_invalid_argument(L"Unknown visual state target " + change.target);
            auto dp = find_property(target, change.property);
            if (!dp)
            {
                // XBF can store attached property paths without the XAML parentheses.
                auto path = std::wstring_view(change.property);
                if (path.size() > 2 && path.starts_with(L'(') && path.ends_with(L')'))
                    path = path.substr(1, path.size() - 2);
                if (auto prefix = path.find(L':'); prefix != path.npos) path.remove_prefix(prefix + 1);
                if (auto split = path.rfind(L'.'); split != path.npos)
                    for (auto key : properties)
                        if (key->attached && key->name == path.substr(split + 1) &&
                            key->owner.substr(key->owner.rfind(L'.') + 1) == path.substr(0, split)) dp = property(*key);
            }
            if (!dp) throw hresult_invalid_argument(L"Unknown visual state member " + change.property);
            auto& key = descriptor(dp);
            Object value{ nullptr };
            using Kind = VisualState::Change::Kind;
            if (change.kind == Kind::Literal) value = literal(key, change.text);
            else if (change.kind == Kind::Binding)
            {
                if (!control) throw hresult_invalid_argument(L"Missing templated control");
                if (auto source = find_property(control, change.text)) value = control.GetValue(source);
                else
                {
                    value = Data::implementation::BindingExpression::evaluate(control, change.text);
                    if (!value) throw hresult_invalid_argument(L"Invalid visual state binding path");
                }
            }
            else if (change.kind == Kind::Static) value = next->resolve(change.text);
            else
            {
                auto owner = target.try_as<Element>();
                auto resource = get_self<FrameworkElement>(owner ? owner : root)->resource(change.text);
                value = resource ? *resource : next->resolve(change.text);
            }
            value = converted_value(key.xbfProperty, value);
            key.validate(value);
            updates.push_back({ target, &key, value, change.setter && !!before });
        }

        auto revision = ++data->revision;
        RaiseCurrentStateChanging(group, before, state, control);
        if (revision != data->revision) return false;
        data->stop();
        if (revision != data->revision) return false;
        data->current.set(state);
        // Discrete keyframes take effect synchronously. VisualState.Setters
        // are dispatched before the change events, with removals following them.
        auto queue = data->DispatcherQueue();
        std::vector<VisualStateGroup::Applied> removals;
        auto old = std::exchange(data->applied, {});
        for (auto const& entry : old)
        {
            if (auto target = entry.target.get())
                if (std::none_of(updates.begin(), updates.end(),
                    [&](auto const& item) { return item.target == target && item.key == entry.property; }))
                {
                    if (entry.deferred && queue) removals.push_back(entry);
                    else get_self<DependencyObject>(target)->update(*entry.property, DependencyObject::Source::Animation, std::nullopt);
                }
            if (revision != data->revision) return false;
        }
        for (auto const& item : updates)
        {
            data->applied.push_back({ make_weak(item.target), item.key, item.deferred });
            auto apply = [item, weak = make_weak(group), revision]
            {
                auto group = weak.get();
                if (!group || get_self<VisualStateGroup>(group)->revision != revision) return;
                get_self<DependencyObject>(item.target)->update(*item.key, DependencyObject::Source::Animation, item.value);
            };
            if (!item.deferred || !queue || !queue.TryEnqueue(apply)) apply();
            if (revision != data->revision) return false;
        }
        using Story = Xaml::Media::Animation::Storyboard;
        using Player = Xaml::Media::Animation::implementation::Storyboard;
        Story transition{ nullptr };
        if (state && transitions && data->transitions.get())
        {
            int best = -1;
            for (auto const& item : data->Transitions())
            {
                auto from = item.From(), to = item.To();
                if (!from.empty() && (!before || from != before.Name())) continue;
                if (!to.empty() && to != state.Name()) continue;
                int score = (from.empty() ? 0 : 1) + (to.empty() ? 0 : 2);
                if (score <= best) continue;
                best = score;
                transition = item.Storyboard();
            }
        }
        auto enter = [weak = make_weak(group), host = weak_ref<Control>(control), hasControl = !!control, scope = make_weak(root),
            previous = weak_ref<State>(before), revision](auto const&, auto const&)
        {
            auto group = weak.get();
            auto control = host.get();
            auto root = scope.get();
            if (!group || (hasControl && !control) || !root) return;
            auto data = get_self<VisualStateGroup>(group);
            if (data->revision != revision) return;
            data->stop();
            if (data->revision != revision) return;
            auto current = data->CurrentState();
            if (auto story = current ? current.Storyboard() : nullptr)
            {
                data->running.set(story);
                get_self<Player>(story)->begin(root);
            }
            if (data->revision == revision)
                notify_state(group, previous.get(), current, control, L"Microsoft.UI.Xaml.VisualStateGroup.CurrentStateChanged");
        };
        if (transition)
        {
            data->running.set(transition);
            data->completion = transition.Completed(enter);
            try { get_self<Player>(transition)->begin(root); }
            catch (...) { if (data->revision == revision) data->stop(); throw; }
        }
        else enter(nullptr, nullptr);
        if (!removals.empty())
        {
            auto clear = [group, removals = std::move(removals)]
            {
                auto& current = get_self<VisualStateGroup>(group)->applied;
                for (auto& entry : removals)
                    if (auto target = entry.target.get())
                        if (std::none_of(current.begin(), current.end(), [&](auto& item)
                            { return item.target.get() == target && item.property == entry.property; }))
                            get_self<DependencyObject>(target)->update(*entry.property, DependencyObject::Source::Animation, std::nullopt);
            };
            if (!queue.TryEnqueue(UI::Dispatching::DispatcherQueuePriority::Low, clear)) clear();
        }
        return true;
    }
}
