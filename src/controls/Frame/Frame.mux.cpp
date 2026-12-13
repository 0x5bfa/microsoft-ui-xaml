// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "Frame.mux.h"
#include "controls/Page/Page.mux.h"
#include "runtime/Application/Application.mux.h"
#include "runtime/NavigatingCancelEventArgs/NavigatingCancelEventArgs.mux.h"
#include "runtime/NavigationEventArgs/NavigationEventArgs.mux.h"
#include "runtime/NavigationFailedEventArgs/NavigationFailedEventArgs.mux.h"
#include "runtime/PageStackEntry/PageStackEntry.mux.h"
#include "runtime/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using StackVector = ObjectVector<Navigation::PageStackEntry>;
    using StackItem = Navigation::implementation::PageStackEntry;
    using NavigationArgs = Navigation::implementation::NavigationEventArgs;
    using CancelArgs = Navigation::implementation::NavigatingCancelEventArgs;
    using FailureArgs = Navigation::implementation::NavigationFailedEventArgs;

    namespace
    {
        struct Flag
        {
            explicit Flag(bool& flag) : target(flag), old(std::exchange(flag, true)) {}
            ~Flag() { target = old; }
            bool& target;
            bool old;
        };

        // Frame reports the original HRESULT through NavigationFailed and
        // a separate E_UNEXPECTED error through Application.UnhandledException.
        struct UnhandledNavigation : implements<UnhandledNavigation, Xaml::IUnhandledExceptionEventArgs>
        {
            hstring GetRuntimeClassName() const { return hstring(name_of<Xaml::UnhandledExceptionEventArgs>()); }
            hresult Exception() { return E_UNEXPECTED; }
            hstring Message() { return L"Microsoft.UI.Xaml.Controls.Frame.NavigationFailed was unhandled."; }
            bool Handled() { return handled; }
            void Handled(bool value) { handled = value; }
            bool handled{};
        };

        void report_unhandled()
        {
            if (auto app = Xaml::implementation::Application::Current())
                get_self<Xaml::implementation::Application>(app)->m_UnhandledException(
                    app, make<UnhandledNavigation>().as<Xaml::UnhandledExceptionEventArgs>());
        }
    }

    Frame::Object Frame::initial(Property const& key)
    {
        if (&key == &BackStackDescriptor || &key == &ForwardStackDescriptor)
        {
            auto stack = create_stack(&key == &BackStackDescriptor);
            initialize(key, stack);
            return stack;
        }
        if (&key == &IsTabStopDescriptor) return box_value(false);
        if (&key == &HorizontalContentAlignmentDescriptor) return box_value(Xaml::HorizontalAlignment::Stretch);
        if (&key == &VerticalContentAlignmentDescriptor) return box_value(Xaml::VerticalAlignment::Stretch);
        return ContentControl::initial(key);
    }

    void Frame::replaced(Property const& key, Object const& old, Object const& value)
    {
        ContentControl::replaced(key, old, value);
        if (&key == &SourcePageTypeDescriptor && !navigating) Navigate(SourcePageType());
        else if (&key == &CacheSizeDescriptor) trim_cache();
        else if (&key == &TemplateDescriptor)
        {
            previous.detach();
            next.detach();
        }
    }

    void Frame::Part::detach()
    {
        if (auto part = button.get()) part.Click(token);
        button = {};
        token = {};
    }

    void Frame::OnApplyTemplate()
    {
        ContentControl::OnApplyTemplate();
        auto attach = [this](Part& part, hstring const& name, bool back)
        {
            part.detach();
            if (auto button = GetTemplateChild(name).try_as<Primitives::ButtonBase>())
            {
                part.button = button;
                part.token = button.Click([weak = get_weak(), back](auto const&, auto const&)
                {
                    if (auto frame = weak.get())
                    {
                        if (back) frame->GoBack();
                        else frame->GoForward();
                    }
                });
            }
        };
        attach(previous, L"BackButton", true);
        attach(next, L"ForwardButton", false);
    }

    event_token Frame::NavigationFailed(Navigation::NavigationFailedEventHandler const& handler)
    {
        // Handled controls error propagation after all subscribers have run.
        return AddEvent(L"Microsoft.UI.Xaml.Controls.Frame.NavigationFailed", handler, true);
    }

    void Frame::NavigationFailed(event_token const& token) noexcept
    {
        RemoveEvent(L"Microsoft.UI.Xaml.Controls.Frame.NavigationFailed", token);
    }

    Frame::Stack Frame::create_stack(bool back)
    {
        auto vector = make_self<StackVector>();
        vector->validate = [weak = get_weak()](StackVector::List const&, StackVector::List const& values)
        {
            auto frame = weak.get();
            if (!frame || frame->changingStacks) return;
            if (frame->pending)
                throw hresult_error(HRESULT_FROM_WIN32(ERROR_INVALID_OPERATION), L"The frame is navigating.");
            auto identity = frame->self().as<Controls::Frame>();
            for (auto const& item : values)
            {
                if (!item) throw hresult_invalid_argument();
                if (auto owner = get_self<StackItem>(item)->owner.get(); owner && owner != identity)
                    throw hresult_error(HRESULT_FROM_WIN32(ERROR_INVALID_OPERATION), L"The page stack entry belongs to another frame.");
            }
        };
        vector->changed = [weak = get_weak(), back](StackVector::List const& old, StackVector::List const&)
        {
            auto frame = weak.get();
            if (!frame || frame->changingStacks) return;
            auto state = frame->history();
            frame->update_owners(old, state);
            if (back)
            {
                frame->update(CanGoBackDescriptor, Source::Inherited, box_value(!state.back.empty()));
                frame->update(BackStackDepthDescriptor, Source::Inherited, box_value(static_cast<int32_t>(frame->BackStack().Size())));
            }
            else frame->update(CanGoForwardDescriptor, Source::Inherited, box_value(!state.forward.empty()));
        };
        return vector.as<Stack>();
    }

    Frame::History Frame::history()
    {
        return { get_self<StackVector>(BackStack())->snapshot(), current.get(), get_self<StackVector>(ForwardStack())->snapshot() };
    }

    void Frame::update_owners(std::vector<Entry> const& removed, History const& after)
    {
        // An entry can be shared by multiple slots of one frame. Release
        // ownership only after it disappears from both stacks and current.
        std::set<Entry> entries(after.back.begin(), after.back.end());
        entries.insert(after.forward.begin(), after.forward.end());
        if (after.current) entries.insert(after.current);
        auto owner = make_weak(self().as<Controls::Frame>());
        for (auto const& item : entries) get_self<StackItem>(item)->owner = owner;
        for (auto const& item : removed)
            if (!entries.contains(item)) get_self<StackItem>(item)->owner = {};
    }

    void Frame::set_history(History const& before, History const& after)
    {
        Flag editing(changingStacks);
        auto removed = before.back;
        removed.insert(removed.end(), before.forward.begin(), before.forward.end());
        if (before.current) removed.push_back(before.current);
        if (before.back != after.back) BackStack().ReplaceAll(after.back);
        if (before.forward != after.forward) ForwardStack().ReplaceAll(after.forward);
        current.set(after.current);
        update_owners(removed, after);
    }

    void Frame::update_source(Type const& type)
    {
        SourcePageType(type);
        update(CurrentSourcePageTypeDescriptor, Source::Inherited, box_value(type));
    }

    void Frame::update_availability(History const& state)
    {
        update(CanGoBackDescriptor, Source::Inherited, box_value(!state.back.empty()));
        update(CanGoForwardDescriptor, Source::Inherited, box_value(!state.forward.empty()));
    }

    void Frame::commit(Entry const& entry, Mode direction)
    {
        auto before = history();
        auto after = before;
        if (direction == Mode::New) after.forward.clear();
        else if (direction == Mode::Back) after.back.pop_back();
        else after.forward.pop_back();

        if (before.current)
            (direction == Mode::Back ? after.forward : after.back).push_back(before.current);
        after.current = entry;

        auto oldType = CurrentSourcePageType();
        try
        {
            // Preserve the order observed by DP callbacks in CommitNavigation.
            update_availability(after);
            update_source(entry.SourcePageType());
            set_history(before, after);
            update(BackStackDepthDescriptor, Source::Inherited, box_value(static_cast<int32_t>(after.back.size())));
        }
        catch (...)
        {
            try
            {
                set_history(history(), before);
                update_availability(before);
                update_source(oldType);
                update(BackStackDepthDescriptor, Source::Inherited, box_value(static_cast<int32_t>(before.back.size())));
            }
            catch (...) {}
            throw;
        }
    }

    void Frame::trim_cache()
    {
        auto size = static_cast<uint32_t>(CacheSize());
        while (transient.size() > size)
        {
            auto key = std::move(transient.front());
            transient.pop_front();
            cache.erase(key);
        }
    }

    void Frame::evict(hstring const& name)
    {
        transient.remove(name);
        cache.erase(name);
    }

    Controls::Page Frame::load(Entry const& entry)
    {
        auto type = entry.SourcePageType();
        auto const& name = type.Name;
        Controls::Page page{ nullptr };
        if (auto found = cache.find(name); found != cache.end())
        {
            page = found->second.get();
            auto pos = std::find(transient.begin(), transient.end(), name);
            if (pos != transient.end()) transient.splice(transient.end(), transient, pos);
        }
        else
        {
            auto instance = navigation::activate(type);
            page = instance.try_as<Controls::Page>();
            if (!page) throw hresult_no_interface(L"The target of a frame navigation must be a Page.");

            // Only Enabled pages participate in LRU eviction. As in
            // NavigationCache, a zero-sized cache admits no new pages.
            auto policy = page.NavigationCacheMode();
            if (CacheSize() != 0 && policy != Navigation::NavigationCacheMode::Disabled)
            {
                auto [item, inserted] = cache.try_emplace(name, tracking);
                try
                {
                    item->second.set(page);
                    if (policy == Navigation::NavigationCacheMode::Enabled) transient.push_back(name);
                }
                catch (...)
                {
                    if (inserted) cache.erase(item);
                    throw;
                }
                trim_cache();
            }
        }

        get_self<Page>(page)->prepare_navigation(self().as<Controls::Frame>(), [weak = get_weak(), name]
        {
            if (auto frame = weak.get()) frame->evict(name);
        });
        return page;
    }

    void Frame::set_navigation_transition(Transition const& info)
    {
        if (auto item = current.get()) get_self<StackItem>(item)->set_transition(info);
    }

    bool Frame::Navigate(Type const& type, Object const& parameter, Transition const& info)
    {
        return navigate_new(type, parameter, info, true);
    }

    bool Frame::NavigateToType(Type const& type, Object const& parameter, Options const& options)
    {
        if (!options) return Navigate(type, parameter);
        return navigate_new(type, parameter, options.TransitionInfoOverride(), options.IsNavigationStackEnabled());
    }

    bool Frame::navigate_new(Type const& type, Object const& parameter, Transition const& info, bool record)
    {
        tracking.check_thread();
        if (navigating) return false;
        Flag guard(navigating);
        if (type.Name.empty()) throw hresult_error(E_POINTER);
        auto entry = Entry(navigation::page_type(type), parameter, info);
        return navigate(entry, Mode::New, record);
    }

    void Frame::GoBack(Transition const& info)
    {
        tracking.check_thread();
        if (navigating) return;
        Flag guard(navigating);
        if (info) set_navigation_transition(info);
        auto stack = BackStack();
        if (!stack.Size()) throw hresult_error(E_FAIL);
        if (navigate(stack.GetAt(stack.Size() - 1), Mode::Back, true))
            Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::GoBack, self());
    }

    void Frame::GoForward()
    {
        tracking.check_thread();
        if (navigating) return;
        Flag guard(navigating);
        auto stack = ForwardStack();
        if (!stack.Size()) throw hresult_error(E_FAIL);
        navigate(stack.GetAt(stack.Size() - 1), Mode::Forward, true);
    }

    bool Frame::notify_navigating(Entry const& entry, Mode direction)
    {
        auto args = make<CancelArgs>(entry, direction);
        raise<Navigation::NavigatingCancelEventHandler>(L"Microsoft.UI.Xaml.Controls.Frame.Navigating", self(), args);
        if (!args.Cancel())
        {
            if (auto oldPage = Content().try_as<Controls::Page>())
            {
                args = make<CancelArgs>(entry, direction);
                oldPage.as<Controls::IPageOverrides>().OnNavigatingFrom(args);
            }
        }
        if (!args.Cancel()) return true;
        raise<Navigation::NavigationStoppedEventHandler>(L"Microsoft.UI.Xaml.Controls.Frame.NavigationStopped",
            self(), make<NavigationArgs>(entry, direction, nullptr));
        return false;
    }

    bool Frame::navigate(Entry const& entry, Mode direction, bool record)
    {
        Flag lock(pending);
        // A canceled navigation successfully completes the request. A
        // reentrant Navigate, on the other hand, is suppressed before this point.
        if (!notify_navigating(entry, direction)) return true;

        auto old = Content();
        try
        {
            change_content(entry, direction, record);
        }
        catch (...)
        {
            auto error = to_hresult();
            auto args = make<FailureArgs>(entry.SourcePageType(), error);
            try
            {
                raise<Navigation::NavigationFailedEventHandler>(L"Microsoft.UI.Xaml.Controls.Frame.NavigationFailed",
                    self(), args);
                if (!args.Handled()) report_unhandled();
            }
            catch (...) { /* Preserve the original navigation failure. */ }
            try { if (Content() != old) Content(old); }
            catch (...) {}
            if (!args.Handled()) throw;
        }
        return true;
    }

    void Frame::change_content(Entry const& entry, Mode direction, bool record)
    {
        auto oldPage = Content().try_as<Controls::Page>();
        auto page = load(entry);
        auto source = current.get();
        mode = direction;
        transition.set(direction == Mode::Back && source ?
            source.NavigationTransitionInfo() : entry.NavigationTransitionInfo());

        bool commitHistory = record && IsNavigationStackEnabled();
        Content(page);
        if (commitHistory) commit(entry, direction);
        pending = false;

        // Each receiver gets its own mutable args (including Uri). Event
        // handlers see the new content, source type and committed stacks.
        raise<Navigation::NavigatedEventHandler>(L"Microsoft.UI.Xaml.Controls.Frame.Navigated",
            self(), make<NavigationArgs>(entry, direction, page));
        if (oldPage) oldPage.as<Controls::IPageOverrides>().OnNavigatedFrom(make<NavigationArgs>(entry, direction, page));
        page.as<Controls::IPageOverrides>().OnNavigatedTo(make<NavigationArgs>(entry, direction, page));
    }

    void Frame::notify_page(bool saving)
    {
        auto item = current.get();
        if (!item) return;
        auto page = Content().try_as<Controls::Page>();
        if (!page) throw hresult_error(E_POINTER);
        auto args = make<NavigationArgs>(item, saving ? Mode::Forward : Mode::Back, page);
        auto callbacks = page.as<Controls::IPageOverrides>();
        if (saving) callbacks.OnNavigatedFrom(args);
        else callbacks.OnNavigatedTo(args);
    }

    hstring Frame::GetNavigationState()
    {
        tracking.check_thread();
        notify_page(true);
        return history().serialize();
    }

    void Frame::SetNavigationState(hstring const& state, bool suppressNavigate)
    {
        tracking.check_thread();
        if (state.empty()) throw hresult_error(E_POINTER);
        if (navigating) throw hresult_error(HRESULT_FROM_WIN32(ERROR_INVALID_OPERATION));
        {
            Flag guard(navigating);
            Flag lock(pending);
            auto restored = History::deserialize(state, suppressNavigate);
            auto before = history();
            auto old = Content();
            auto oldType = CurrentSourcePageType();
            try
            {
                set_history(before, restored);
                update(BackStackDepthDescriptor, Source::Inherited, box_value(static_cast<int32_t>(restored.back.size())));
                if (suppressNavigate) Content(nullptr);
                else
                {
                    if (restored.current) Content(load(restored.current));
                    update_availability(restored);
                    if (restored.current) update_source(restored.current.SourcePageType());
                }
            }
            catch (...)
            {
                try
                {
                    set_history(history(), before);
                    Content(old);
                    update_availability(before);
                    update_source(oldType);
                    update(BackStackDepthDescriptor, Source::Inherited, box_value(static_cast<int32_t>(before.back.size())));
                }
                catch (...) {}
                throw;
            }
            mode = Mode::New;
            transition.set(restored.current ? restored.current.NavigationTransitionInfo() : nullptr);
        }
        // The restored page may initiate another navigation in OnNavigatedTo.
        notify_page(false);
    }
}
