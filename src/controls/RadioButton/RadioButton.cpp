// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_CHECKBOX_1)
    RadioButton::RadioButton() { choice_defaults(*this); }
#elif defined(WINUI_XAML_CHECKBOX_2)
    RadioButton::Visual RadioButton::default_content() { return choice_content(*this, true); }
#elif defined(WINUI_XAML_CHECKBOX_3)
    void RadioButton::update_state(bool transitions) { choice_state(*this, true, transitions); }
#elif defined(WINUI_XAML_CHECKBOX_4)
    RadioButton::Peer RadioButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::RadioButtonAutomationPeer(self().as<Controls::RadioButton>());
    }
#elif defined(WINUI_XAML_CHECKBOX_5)
    void RadioButton::invoke()
    {
        if (!enabled()) return;
        overridable().OnToggle();
        ButtonBase::invoke();
    }

    std::vector<Controls::RadioButton> RadioButton::members()
    {
        auto scope = visual_parent();
        auto name = GroupName();
        if (!name.empty() && scope)
            while (auto parent = node(scope).visual_parent()) scope = parent;

        // Snapshot the group before Unchecked handlers are allowed to modify the visual tree.
        std::vector<Controls::RadioButton> result;
        auto collect = [&](auto&& visit, Visual const& parent) -> void
        {
            auto children = node(parent).children();
            std::stable_sort(children.begin(), children.end(), [](auto const& left, auto const& right)
            {
                return left.TabIndex() < right.TabIndex();
            });
            for (auto const& child : children)
            {
                if (auto radio = child.try_as<Controls::RadioButton>(); radio && radio.GroupName() == name)
                    result.push_back(radio);
                if (!name.empty()) visit(visit, child);
            }
        };
        if (scope) collect(collect, scope);
        return result;
    }

    void RadioButton::update_group()
    {
        if (auto value = IsChecked(); value && !value.Value()) return;
        auto me = self();
        for (auto const& other : members())
        {
            if (other == me || other.GroupName() != GroupName()) continue;
            if (auto value = IsChecked(); value && !value.Value()) return;
            if (auto value = other.IsChecked(); !value || value.Value()) other.IsChecked(false);
        }
    }

    void RadioButton::context_changed()
    {
        Toggle::context_changed();
        update_group();
    }

    void RadioButton::changing_root(bool live)
    {
        Toggle::changing_root(live);
        if (live) update_group();
    }

    void RadioButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &IsCheckedDescriptor && unbox_value_or<bool>(next, false)) update_group();
        Toggle::replaced(key, old, next);
        if (&key == &GroupNameDescriptor) update_group();
        if (affects_state(key, !!Template())) update_state(true);
        if (&key != &IsCheckedDescriptor) return;
        bool before = unbox_value_or<bool>(old, false), after = unbox_value_or<bool>(next, false);
        if (before == after) return;
        auto eventId = after ? Events::SelectionItemPatternOnElementSelected : Events::SelectionItemPatternOnElementRemovedFromSelection;
        if (Peer::ListenerExists(eventId) || Peer::ListenerExists(Events::PropertyChanged))
            if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
            {
                current.RaisePropertyChangedEvent(Automation::SelectionItemPatternIdentifiers::IsSelectedProperty(),
                    box_value(before), box_value(after));
                current.RaiseAutomationEvent(eventId);
            }
    }

    void RadioButton::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        if (e.Key() == Key::Enter) return;
        Toggle::OnKeyDown(e);
        auto key = e.OriginalKey();
        bool forward = key == Key::Right || key == Key::Down;
        if (e.Handled() || (!forward && key != Key::Left && key != Key::Up)) return;
        e.Handled(true);
        auto group = members();
        auto here = std::find(group.begin(), group.end(), self().as<Controls::RadioButton>());
        if (here == group.end()) return;
        auto index = static_cast<size_t>(here - group.begin());
        for (size_t i = 1; i < group.size(); ++i)
        {
            index = (index + (forward ? 1 : group.size() - 1)) % group.size();
            auto const& item = group[index];
            if (item.IsEnabled() && item.IsTabStop() && item.Visibility() == Xaml::Visibility::Visible &&
                item.Focus(Xaml::FocusState::Keyboard)) break;
        }
    }
#else
#include "Controls.RadioButton.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void RadioButton::OnToggle() { IsChecked(true); }
}
#endif
