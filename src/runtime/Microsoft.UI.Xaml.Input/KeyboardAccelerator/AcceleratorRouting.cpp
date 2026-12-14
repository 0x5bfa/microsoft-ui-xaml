// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/KeyboardAccelerator.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ProcessKeyboardAcceleratorEventArgs/ProcessKeyboardAcceleratorEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace mux::runtime::accelerators
{
    using namespace winrt;
    using Node = xaml::implementation::UIElement;
    using Accelerator = xaml::Input::implementation::KeyboardAccelerator;
    using EventArgs = xaml::Input::implementation::ProcessKeyboardAcceleratorEventArgs;

    namespace
    {
        // UIElement exposes a getter but no public DP identifier. Internal
        // command bindings can supply a separate collection for each owner.
        constexpr Property listProperty{
            L"Microsoft.UI.Xaml.UIElement", L"KeyboardAccelerators", 135, 2007, true, false, true,
            &default_value<List>, &values_equal<List>, &validate_value<List>, &applies_to<Visual>, nullptr
        };

        // Store the registration order on the root content. Weak entries do
        // not retain detached controls, including the contents of flyouts.
        using Entries = std::vector<weak_ref<Visual>>;
        struct Owners : implements<Owners, Object> { Entries entries; };
        constexpr Property ownersProperty{
            L"Microsoft.UI.Xaml.UIElement", L"KeyboardAcceleratorOwners", 0, 0, true, false, false,
            &default_value<Object>, &values_equal<Object>, &validate_value<Object>, &applies_to<Visual>, nullptr
        };

        Entries live(xaml::XamlRoot const& root)
        {
            auto content = root ? root.Content() : nullptr;
            if (!content) return {};
            auto state = content.GetValue(property(ownersProperty));
            if (!state) return {};
            auto& entries = get_self<Owners>(state)->entries;
            std::erase_if(entries, [&](auto const& weak)
            {
                auto element = weak.get();
                return !element || element.XamlRoot() != root;
            });
            // Callbacks can detach elements or register more accelerators.
            return entries;
        }

        bool valid(Key key, Modifiers modifiers)
        {
            auto code = static_cast<int>(key);
            return (key >= Key::Number0 && key <= Key::Z) ||
                (key >= Key::NumberPad0 && key <= Key::Divide) ||
                (key >= Key::F1 && key <= Key::F24) ||
                (code >= VK_OEM_1 && code < VK_OEM_3) ||
                key == Key::Enter || key == Key::Escape || key == Key::Back ||
                (key == Key::Tab && (modifiers & Modifiers::Control) != Modifiers::None) ||
                (key >= Key::Space && key <= Key::Down) ||
                (key >= Key::Snapshot && key <= Key::Delete);
        }

        bool in_scope(Visual current, xaml::DependencyObject const& owner)
        {
            if (!current || !owner) return true;
            for (; current; current = Node::node(current).visual_parent())
                if (current == owner) return true;
            return false;
        }

        // A matched but unhandled accelerator ends a search of its own kind.
        // The caller can still continue with the next stage of processing.
        std::optional<bool> match(Visual const& owner, Key key, Modifiers modifiers,
            Visual const& focus, bool local, Visual const& scope)
        {
            auto items = owner.GetValue(collection_property()).try_as<List>();
            if (!items || !Node::node(owner).enabled()) return std::nullopt;
            for (auto current = owner; current; current = Node::node(current).visual_parent())
                if (current.Visibility() != xaml::Visibility::Visible) return std::nullopt;

            for (auto const& item : items)
            {
                if (!item.IsEnabled() || item.Key() != key || item.Modifiers() != modifiers) continue;
                auto target = item.ScopeOwner();
                if ((!local && target != scope) || !in_scope(focus, target)) continue;
                return get_self<Accelerator>(item)->invoke(owner);
            }
            return std::nullopt;
        }

        bool search(xaml::XamlRoot const& root, Key key, Modifiers modifiers,
            Visual const& focus, Visual const& scope)
        {
            for (auto const& weak : live(root))
            {
                auto owner = weak.get();
                if (!owner || owner.XamlRoot() != root) continue;
                if (auto result = match(owner, key, modifiers, focus, false, scope)) return *result;
            }
            return false;
        }

        Result dispatch(Visual const& element, Key key, Modifiers modifiers, Visual const& focus)
        {
            if (match(element, key, modifiers, focus, true, nullptr).value_or(false) ||
                search(element.XamlRoot(), key, modifiers, focus, element)) return { true };

            auto args = make_self<EventArgs>(key, modifiers);
            auto projected = args.as<Args>();
            element.as<xaml::IUIElementOverrides>().OnProcessKeyboardAccelerators(projected);
            if (!projected.Handled())
            {
                using Handler = winrt::Windows::Foundation::TypedEventHandler<Visual, Args>;
                Node::node(element).raise<Handler>(L"Microsoft.UI.Xaml.UIElement.ProcessKeyboardAccelerators", element, projected);
            }
            return { projected.Handled(), args->handledShouldNotImpedeTextInput };
        }

        Result subtree(Visual const& element, Key key, Modifiers modifiers, Visual const& focus)
        {
            auto result = dispatch(element, key, modifiers, focus);
            if (!result.handled)
            {
                for (auto const& child : Node::node(element).children())
                {
                    auto& node = Node::node(child);
                    if (node.visual_parent() != element || !node.enabled()) continue;
                    result = subtree(child, key, modifiers, focus);
                    if (result.handled) break;
                }
            }
            return result;
        }
    }

    Identifier collection_property() { return property(listProperty); }

    List collection(Visual const& owner)
    {
        if (auto list = owner.GetValue(collection_property()).try_as<List>()) return list;
        auto list = attached_list<xaml::Input::KeyboardAccelerator>(owner, listProperty);
        connected(owner);
        return list;
    }

    void connected(Visual const& owner)
    {
        auto root = owner.XamlRoot();
        if (!root || !owner.GetValue(collection_property())) return;
        auto content = root.Content();
        if (!content) return;
        auto state = content.GetValue(property(ownersProperty));
        if (!state)
        {
            state = make<Owners>();
            Node::node(content).initialize(ownersProperty, state);
        }
        auto& entries = get_self<Owners>(state)->entries;
        std::erase_if(entries, [&](auto const& weak)
        {
            auto element = weak.get();
            return !element || element.XamlRoot() != root || element == owner;
        });
        entries.emplace_back(owner);
    }

    Modifiers current_modifiers()
    {
        auto pressed = [](int key) { return (GetKeyState(key) & 0x8000) != 0; };
        Modifiers modifiers{};
        if (pressed(VK_CONTROL)) modifiers |= Modifiers::Control;
        if (pressed(VK_MENU)) modifiers |= Modifiers::Menu;
        if (pressed(VK_SHIFT)) modifiers |= Modifiers::Shift;
        if (pressed(VK_LWIN) || pressed(VK_RWIN)) modifiers |= Modifiers::Windows;
        return modifiers;
    }

    Result process(Visual const& element, Key key, Modifiers modifiers)
    {
        if (!valid(key, modifiers)) return {};
        return dispatch(element, key, modifiers, nullptr);
    }

    bool global(xaml::XamlRoot const& root, Key key, Modifiers modifiers)
    {
        return valid(key, modifiers) && search(root, key, modifiers, nullptr, nullptr);
    }

    void try_invoke(Visual const& element, Args const& args)
    {
        if (!args) throw hresult_invalid_argument();
        if (!valid(args.Key(), args.Modifiers())) return;
        auto host = Node::node(element).host();
        auto result = subtree(element, args.Key(), args.Modifiers(), host ? host->focused.get() : nullptr);
        args.Handled(result.handled);
        get_self<EventArgs>(args)->handledShouldNotImpedeTextInput = result.keepTextInput;
    }

    void on_process(Visual const& element, Args const& args)
    {
        if (auto flyout = element.ContextFlyout()) flyout.TryInvokeKeyboardAccelerator(args);
        if (!args.Handled())
            if (auto button = element.try_as<xaml::Controls::Button>())
                if (auto flyout = button.Flyout()) flyout.TryInvokeKeyboardAccelerator(args);
    }

    hstring display_text(Visual const& element)
    {
        auto items = element.GetValue(collection_property()).try_as<List>();
        if (!items || !items.Size()) return {};
        return get_self<Accelerator>(items.GetAt(0))->display_text();
    }

    hstring tooltip(Visual const& placementTarget)
    {
        for (auto const& weak : live(placementTarget.XamlRoot()))
        {
            auto owner = weak.get();
            if (!owner || owner.KeyboardAcceleratorPlacementMode() == xaml::Input::KeyboardAcceleratorPlacementMode::Hidden)
                continue;
            auto target = owner.KeyboardAcceleratorPlacementTarget();
            if (target ? target != placementTarget : owner != placementTarget) continue;
            if (auto items = owner.GetValue(collection_property()).try_as<List>())
            {
                for (auto const& item : items)
                {
                    if (!item.IsEnabled()) continue;
                    if (item.Key() != Key::None) return get_self<Accelerator>(item)->display_text();
                    break;
                }
            }
        }
        return {};
    }
}
