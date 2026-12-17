// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/ColorAnimation/ColorAnimation.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/DoubleAnimation/DoubleAnimation.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/PointAnimation/PointAnimation.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Storyboard/Storyboard.h"
#include "xaml/Microsoft.UI.Xaml/StateTriggerBase/StateTriggerBase.h"
#include "xaml/Microsoft.UI.Xaml/TargetPropertyPath/TargetPropertyPath.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateChangedEventArgs/VisualStateChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml.Markup/XamlReader/Syntax.h"
#include <sstream>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;
    using Manager = VisualStateManager;

#define WINUI_XAML_VISUALSTATES_MEMBERS_1
#include "xaml/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.cpp"
#undef WINUI_XAML_VISUALSTATES_MEMBERS_1

#define WINUI_XAML_VISUALSTATES
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.cpp"
#undef WINUI_XAML_VISUALSTATES

#define WINUI_XAML_VISUALSTATES_MEMBERS_2
#include "xaml/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.cpp"
#undef WINUI_XAML_VISUALSTATES_MEMBERS_2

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

#define WINUI_XAML_VISUALSTATES_MEMBERS_3
#include "xaml/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.cpp"
#undef WINUI_XAML_VISUALSTATES_MEMBERS_3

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

    struct StateUpdate
    {
        weak_ref<Xaml::DependencyObject> target;
        Property const* key;
        Object value;
        bool deferred;
    };

    static void clear_state_value(VisualStateGroup::Applied const& entry)
    {
        if (auto target = entry.target.get())
            get_self<DependencyObject>(target)->update(*entry.property, DependencyObject::Source::Animation, std::nullopt);
    }

    static bool apply_state_updates(Manager::Group const& group, std::vector<StateUpdate> const& updates, uint64_t revision,
        bool immediate, std::vector<VisualStateGroup::Applied>& removals)
    {
        auto data = get_self<VisualStateGroup>(group);
        auto queue = data->DispatcherQueue();
        for (auto const& entry : std::exchange(data->applied, {}))
        {
            if (std::none_of(updates.begin(), updates.end(), [&](auto const& item)
                { return item.key == entry.property && item.target.get() == entry.target.get(); }))
            {
                if (!immediate && entry.deferred && queue) removals.push_back(entry);
                else clear_state_value(entry);
            }
            if (revision != data->revision) return false;
        }
        for (auto const& item : updates)
        {
            if (!item.target.get()) continue;
            data->applied.push_back({ item.target, item.key, item.deferred });
            auto apply = [item, weak = make_weak(group), revision]
            {
                auto group = weak.get();
                auto target = item.target.get();
                if (!group || !target || get_self<VisualStateGroup>(group)->revision != revision) return;
                get_self<DependencyObject>(target)->update(*item.key, DependencyObject::Source::Animation, item.value);
            };
            if (immediate || !item.deferred || !queue || !queue.TryEnqueue(apply)) apply();
            if (revision != data->revision) return false;
        }
        return true;
    }

    static bool independent_scalar_target(Xaml::DependencyObject const& target, Property const& property)
    {
        if (&property == &UIElement::OpacityDescriptor) return true;
        if (property.attached && property.owner == L"Microsoft.UI.Xaml.Controls.Canvas" &&
            (property.name == L"Left" || property.name == L"Top"))
        {
            auto element = target.try_as<Xaml::UIElement>();
            return element && get_self<UIElement>(element)->visual_parent().try_as<Controls::Canvas>();
        }
        constexpr std::wstring_view owners[]{
            L"Microsoft.UI.Xaml.Media.RotateTransform", L"Microsoft.UI.Xaml.Media.ScaleTransform",
            L"Microsoft.UI.Xaml.Media.SkewTransform", L"Microsoft.UI.Xaml.Media.TranslateTransform",
            L"Microsoft.UI.Xaml.Media.CompositeTransform", L"Microsoft.UI.Xaml.Media.PlaneProjection",
            L"Microsoft.UI.Xaml.Media.Media3D.CompositeTransform3D",
        };
        return std::find(std::begin(owners), std::end(owners), property.owner) != std::end(owners);
    }

    template<class Animation, class Value>
    static Animation make_transition_curve(Object const& from, Object const& to)
    {
        auto start = from.try_as<Value>();
        auto end = to.try_as<Value>();
        if (!start || !end || *start == *end) return nullptr;
        Animation animation;
        animation.From(*start);
        animation.To(*end);
        return animation;
    }

    static Xaml::Media::Animation::Storyboard transition_storyboard(Manager::Element const& root, Xaml::VisualTransition const& transition,
        VisualStateGroup const& data, std::vector<StateUpdate> const& updates, Xaml::Media::Animation::Storyboard const& destination,
        Xaml::Media::Animation::implementation::Storyboard::ThemeExpansions& expansions)
    {
        namespace Animation = Xaml::Media::Animation;
        using Story = Animation::Storyboard;
        using Player = Animation::implementation::Storyboard;
        auto explicitStory = transition.Storyboard();
        auto duration = transition.GeneratedDuration();
        if (duration.Type == DurationType::Automatic ||
            (duration.Type == DurationType::TimeSpan && duration.TimeSpan.count() <= 0))
        {
            if (!explicitStory) return nullptr;
            Story result;
            result.Children().Append(explicitStory);
            return result;
        }

        Story result;
        Story generated;
        generated.Duration(duration);
        auto claims = [&](Story const& story, bool destinationState)
        {
            return story ? get_self<Player>(story)->animation_targets(root, destinationState, expansions) :
                std::vector<Player::TargetProperty>{};
        };
        auto explicitTargets = claims(explicitStory, false);
        auto destinationTargets = claims(destination, true);
        std::vector<Player::TargetProperty> animated;
        auto matches = [](auto const& entries, Xaml::DependencyObject const& target, Property const* key)
        {
            return std::any_of(entries.begin(), entries.end(), [&](auto const& entry)
                { return entry.key == key && entry.target.get() == target; });
        };
        auto animate = [&](Xaml::DependencyObject const& target, Property const* key, Object const& to)
        {
            if (!target || matches(explicitTargets, target, key) || matches(animated, target, key)) return;
            bool color = key->owner == L"Microsoft.UI.Xaml.Media.SolidColorBrush" && key->name == L"Color";
            bool origin = &UIElement::RenderTransformOriginDescriptor == key;
            if (!color && !origin && !independent_scalar_target(target, *key)) return;
            auto from = target.GetValue(property(*key));
            auto append = [&](auto const& animation)
            {
                if (!animation) return;
                animation.Duration(origin ? Duration{ {}, DurationType::TimeSpan } : duration);
                if (!origin) animation.EasingFunction(transition.GeneratedEasingFunction());
                Story::SetTarget(animation, target);
                auto path = key->attached
                    ? L"(" + hstring(key->owner.substr(key->owner.rfind(L'.') + 1)) + L"." + hstring(key->name) + L")"
                    : hstring(key->name);
                Story::SetTargetProperty(animation, path);
                generated.Children().Append(animation);
                animated.push_back({ make_weak(target), key });
            };
            if (color) append(make_transition_curve<Animation::ColorAnimation, winrt::Windows::UI::Color>(from, to));
            else if (origin) append(make_transition_curve<Animation::PointAnimation, winrt::Windows::Foundation::Point>(from, to));
            else append(make_transition_curve<Animation::DoubleAnimation, double>(from, to));
        };
        for (auto const& item : destinationTargets)
            if (item.initial) animate(item.target.get(), item.key, item.initial);
        for (auto const& item : updates)
        {
            auto target = item.target.get();
            if (target && !matches(destinationTargets, target, item.key)) animate(target, item.key, item.value);
        }
        auto returnToBase = [&](weak_ref<Xaml::DependencyObject> const& weak, Property const* key)
        {
            auto target = weak.get();
            if (target && !matches(destinationTargets, target, key) && !matches(updates, target, key))
                animate(target, key, target.GetAnimationBaseValue(property(*key)));
        };
        for (auto const& item : data.applied) returnToBase(item.target, item.property);
        if (auto running = data.running.get())
            for (auto const& item : get_self<Player>(running)->active_targets())
                returnToBase(item.target, item.key);
        // These timelines run together and completion waits for the longer
        // of the generated duration and the explicit storyboard.
        result.Children().Append(generated);
        if (explicitStory) result.Children().Append(explicitStory);
        return result;
    }

#define WINUI_XAML_VISUALSTATES_MEMBERS_4
#include "xaml/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.cpp"
#undef WINUI_XAML_VISUALSTATES_MEMBERS_4
}
