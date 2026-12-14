// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogButtonClickEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogClosingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogClosedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"
#include "Controls.ContentDialogOpenedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Dialog = Controls::ContentDialog;
        using PopupImpl = Primitives::implementation::Popup;
        template<class Args> using DialogHandler = winrt::Windows::Foundation::TypedEventHandler<Dialog, Args>;

        // Include deferred opens and in-place dialogs, which do not yet (or
        // never will) have a visible entry in the root's popup collection.
        thread_local std::vector<weak_ref<Dialog>> dialogs;

        void forget(Dialog const& value)
        {
            std::erase_if(dialogs, [&](auto const& weak)
            {
                auto current = weak.get();
                return !current || current == value;
            });
        }
    }

    ContentDialog::Operation ContentDialog::ShowAsync(Placement placement)
    {
        tracking.check_thread();
        if (pending) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED);
        if (!host() || host()->closing) throw hresult_error(E_UNEXPECTED, L"Set XamlRoot before showing a ContentDialog.");
        auto parent = visual_parent();
        bool inlineDialog = placement == Placement::InPlace && (parent || self() == XamlRoot().Content());
        for (auto const& weak : dialogs)
        {
            auto other = weak.get();
            if (!other || other.XamlRoot() != XamlRoot()) continue;
            auto implementation = get_self<ContentDialog>(other);
            if (implementation->inPlace != inlineDialog) continue;
            if (!inlineDialog) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED);
            for (auto current = implementation->visual_parent(); current; current = node(current).visual_parent())
                if (current == parent) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED);
        }
        inPlace = inlineDialog;
        ownerRoot = XamlRoot();
        auto request = std::make_shared<Request>();
        dialogs.emplace_back(self().as<Dialog>());
        pending = request;
        try { return show(placement, request); }
        catch (...)
        {
            if (pending == request)
            {
                forget(self().as<Dialog>());
                pending.reset();
            }
            throw;
        }
    }

    ContentDialog::Operation ContentDialog::show(Placement placement, std::shared_ptr<Request> request)
    {
        auto lifetime = get_strong();
        auto cancel = co_await get_cancellation_token();
        try
        {
            auto queue = DispatcherQueue();
            auto thread = GetCurrentThreadId();
            auto weak = get_weak();
            auto token = std::weak_ptr(request);
            cancel.callback([weak, queue, thread, token]
            {
                auto stop = [weak, token]
                {
                    if (auto dialog = weak.get())
                        if (auto operation = token.lock(); operation && operation == dialog->pending)
                            dialog->finish(Result::None);
                };
                if (thread == GetCurrentThreadId()) stop();
                else if (queue) queue.TryEnqueue(stop);
            });
            auto start = [weak, token, placement]
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || operation != dialog->pending) return;
                try { dialog->open(placement); }
                catch (...)
                {
                    if (operation == dialog->pending) dialog->finish(Result::None, std::current_exception());
                }
            };
            // A popup template detached and reinserted in one dispatcher tick
            // cannot play its entrance transition.
            if (inPlace || !queue || !queue.TryEnqueue(start)) start();
        }
        catch (...)
        {
            if (pending == request) finish(Result::None, std::current_exception());
        }
        co_await Wait{ *request };
        if (cancel()) throw hresult_canceled();
        if (request->error) std::rethrow_exception(request->error);
        co_return request->result;
    }

    void ContentDialog::open(Placement placement)
    {
        auto request = pending;
        auto root = ownerRoot.get();
        if (!root || root != XamlRoot() || !host() || host()->closing) throw hresult_error(RO_E_CLOSED);
        previousFocus = host()->focused;
        ApplyTemplate();
        if (pending != request) return;
        visible = true;
        if (inPlace || DispatcherQueue()) watch_state(true);
        if (!inPlace)
        {
            Primitives::Popup layer;
            auto state = get_self<PopupImpl>(layer);
            state->dialog = self().as<Dialog>();
            state->dialogKey = [weak = get_weak()](Key key, Modifiers modifiers)
            {
                auto dialog = weak.get();
                return key != Key::GamepadB && dialog && dialog->handle_key(key, modifiers);
            };
            state->onDismissed = [weak = get_weak(), token = std::weak_ptr(request)]
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || operation != dialog->pending) return;
                auto root = dialog->ownerRoot.get();
                auto owner = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
                if (!owner || owner->closing) dialog->finish(Result::None);
                else dialog->close(Result::None);
            };
            popup.set(layer);
            layer.XamlRoot(root);
            layer.RequestedTheme(ActualTheme());
            layer.FlowDirection(FlowDirection());
#ifdef MUX_PRERELEASE
            layer.ShouldConstrainToRootBounds(placement != Placement::UnconstrainedPopup);
#endif
            if (visual_parent() || root.Content() == self()) transplant(layer);
            else layer.Child(self());
            if (pending != request) return;
            state->drawSmoke = !GetTemplateChild(L"SmokeLayerBackground");
            update_automation();
            update_state(false);
            if (pending != request) return;
            layer.IsOpen(true);
        }
        else update_state(true);
        if (!stateChanged && pending == request) finish_open();
    }

    bool ContentDialog::watch_state(bool entering)
    {
        auto scope = visual.get().try_as<Element>();
        if (!Template() || !scope) return false;
        hstring target = !entering ? L"DialogHidden" : inPlace ? L"DialogShowing" : L"DialogShowingWithoutSmokeLayer";
        for (auto const& group : Xaml::VisualStateManager::GetVisualStateGroups(scope))
        {
            if (group.Name() != L"DialogShowingStates" || (group.CurrentState() && group.CurrentState().Name() == target))
                continue;
            bool found{};
            for (auto const& state : group.States()) if (state.Name() == target) found = true;
            if (!found) continue;
            stateChanged = group.CurrentStateChanged(auto_revoke,
                [weak = get_weak(), token = std::weak_ptr(pending), target, entering](auto const&, Xaml::VisualStateChangedEventArgs const& args)
            {
                auto dialog = weak.get();
                auto request = token.lock();
                if (!dialog || !request || dialog->pending != request || !args.NewState() || args.NewState().Name() != target)
                    return;
                dialog->stateChanged.revoke();
                if (!entering) return dialog->finish(request->result);
                try { dialog->finish_open(); }
                catch (...)
                {
                    if (dialog->pending == request) dialog->finish(Result::None, std::current_exception());
                }
            });
            return true;
        }
        return false;
    }

    void ContentDialog::finish_open()
    {
        auto request = pending;
        if (!request || !visible || opened || finishing) return;
        InvalidateMeasure();
        UpdateLayout();
        if (pending != request) return;
        if (!inPlace || !Template()) animate(true, Result::None);
        focus_initial();
        if (pending != request) return;
        opened = true;
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Show, self());
        if (inPlace) announce(true);
        if (pending != request) return;
        raise<DialogHandler<Controls::ContentDialogOpenedEventArgs>>(L"Microsoft.UI.Xaml.Controls.ContentDialog.Opened",
            self().as<Dialog>(), make<ContentDialogOpenedEventArgs>());
    }

    void ContentDialog::transplant(Primitives::Popup const& layer)
    {
        auto outer = container.get();
        auto content = layout.get();
        if (!outer || !content || outer.Child() != content)
            throw hresult_error(E_FAIL, L"Popup placement requires the Container and LayoutRoot template parts.");

        // Keep template names resolvable by visual state setters after moving
        // LayoutRoot out of its declaring border.
        auto scope = get_self<Xaml::implementation::FrameworkElement>(outer.as<Element>());
        auto remember = [&](auto&& visit, Visual const& item) -> void
        {
            if (auto part = item.try_as<Element>())
            {
                if (part != content && get_self<Xaml::implementation::FrameworkElement>(part)->scopeRoot) return;
                if (!part.Name().empty())
                    scope->namedObjects[part.Name()] = [weak = make_weak(part)]() -> Object { return weak.get(); };
            }
            for (auto const& child : node(item).children()) visit(visit, child);
        };
        remember(remember, content);
        layer.DataContext(DataContext());
        transplanted = true;
        outer.Child(nullptr);
        layer.Child(content);
    }

    void ContentDialog::Hide()
    {
        tracking.check_thread();
        close(Result::None);
    }

    void ContentDialog::close(Result result)
    {
        if (!pending || closing || finishing) return;
        if (!opened) return finish(result);
        closing = true;
        auto request = pending;
        try
        {
            auto args = make_self<ContentDialogClosingEventArgs>(result,
                [weak = get_weak(), token = std::weak_ptr(request), result](bool canceled)
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || dialog->pending != operation) return;
                auto layer = dialog->popup.get();
                if (canceled && (dialog->inPlace || (layer && layer.IsOpen()))) dialog->closing = false;
                else dialog->begin_close(result);
            });
            raise<DialogHandler<Controls::ContentDialogClosingEventArgs>>(L"Microsoft.UI.Xaml.Controls.ContentDialog.Closing",
                self().as<Dialog>(), args.as<Controls::ContentDialogClosingEventArgs>());
            args->finish_dispatch();
        }
        catch (...)
        {
            if (pending == request) closing = false;
            throw;
        }
    }

    void ContentDialog::begin_close(Result result)
    {
        auto request = pending;
        request->result = result;
        ending = true;
        try
        {
            if (auto root = layout.get())
                node(root).update(IsHitTestVisibleDescriptor, Source::Coercion, box_value(false));
            if (pending != request) return;
            if (inPlace && Template())
            {
                if (watch_state(false) && go_to_state(L"DialogHidden", true)) return;
            }
            else if (animate(false, result)) return;
        }
        catch (...)
        {
            if (pending == request) finish(result, std::current_exception());
            return;
        }
        if (pending == request) finish(result);
    }

    bool ContentDialog::animate(bool entering, Result result)
    {
        auto card = background.get();
        if (!card || !host() || !host()->composition || host()->closing || !node(card).compositionVisual) return false;
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        if (!enabled) return false;
        auto view = node(card).compositionVisual;
        auto compositor = view.Compositor();
        auto batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
        auto scale = compositor.CreateVector3KeyFrameAnimation();
        auto opacity = compositor.CreateScalarKeyFrameAnimation();
        auto easing = compositor.CreateCubicBezierEasingFunction({ .1f, .9f }, { .2f, 1.f });
        auto normal = card.Scale();
        Vector expanded{ normal.x * 1.05f, normal.y * 1.05f, normal.z };
        auto size = card.ActualSize();
        view.CenterPoint({ size.x / 2, size.y / 2, 0 });
        scale.Duration(std::chrono::milliseconds(entering ? 250 : 125));
        scale.InsertKeyFrame(0, entering ? expanded : normal);
        scale.InsertKeyFrame(1, entering ? normal : expanded, easing);
        opacity.Duration(std::chrono::milliseconds(entering ? 167 : 83));
        opacity.InsertKeyFrame(0, entering ? 0.f : float(card.Opacity()));
        opacity.InsertKeyFrame(1, entering ? float(card.Opacity()) : 0.f);
        view.StartAnimation(L"Scale", scale);
        view.StartAnimation(L"Opacity", opacity);
        if (!entering)
            batch.Completed([weak = get_weak(), token = std::weak_ptr(pending), result](auto const&, auto const&)
            {
                if (auto dialog = weak.get())
                    if (auto operation = token.lock(); operation && dialog->pending == operation) dialog->finish(result);
            });
        batch.End();
        return true;
    }

    void ContentDialog::click(ButtonKind kind)
    {
        if (!pending || !opened || clicking || closing || finishing) return;
        auto request = pending;
        clicking = true;
        try
        {
            auto args = make_self<ContentDialogButtonClickEventArgs>(
                [weak = get_weak(), token = std::weak_ptr(request), kind, cmd = command(kind), value = parameter(kind)](bool canceled)
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || dialog->pending != operation) return;
                dialog->clicking = false;
                if (canceled || dialog->closing || dialog->finishing) return;
                if (cmd) cmd.Execute(value);
                if (operation == dialog->pending)
                    dialog->close(kind == ButtonKind::Primary ? Result::Primary :
                        kind == ButtonKind::Secondary ? Result::Secondary : Result::None);
            });
            auto name = kind == ButtonKind::Primary ? L"Microsoft.UI.Xaml.Controls.ContentDialog.PrimaryButtonClick" :
                kind == ButtonKind::Secondary ? L"Microsoft.UI.Xaml.Controls.ContentDialog.SecondaryButtonClick" :
                L"Microsoft.UI.Xaml.Controls.ContentDialog.CloseButtonClick";
            raise<DialogHandler<Controls::ContentDialogButtonClickEventArgs>>(name, self().as<Dialog>(),
                args.as<Controls::ContentDialogButtonClickEventArgs>());
            args->finish_dispatch();
        }
        catch (...)
        {
            if (pending == request) clicking = false;
            throw;
        }
    }

    void ContentDialog::finish(Result result, std::exception_ptr error)
    {
        if (!pending || finishing) return;
        auto lifetime = get_strong();
        finishing = true;
        auto request = pending;
        auto value = self().as<Dialog>();
        auto root = ownerRoot.get();
        auto layer = popup.get();
        auto restore = transplanted ? layout.get() : Element{ nullptr };
        auto prior = previousFocus.get();
        stateChanged.revoke();
        forget(value);
        visible = false;
        auto attempt = [&](auto action)
        {
            try { action(); }
            catch (...) { if (!error) error = std::current_exception(); }
        };
        attempt([&] { update_state(false); });
        if (ending)
            if (auto rootElement = layout.get())
                attempt([&] { node(rootElement).update(IsHitTestVisibleDescriptor, Source::Coercion, std::nullopt); });
        if (auto card = background.get(); card && (!inPlace || !Template()))
            attempt([&] { node(card).sync_visual(); });
        if (layer)
        {
            auto state = get_self<PopupImpl>(layer);
            state->onDismissed = {};
            state->dialogKey = {};
            attempt([&] { layer.IsOpen(false); });
            attempt([&] { layer.Child(nullptr); });
            attempt([&] { layer.XamlRoot(nullptr); });
            popup.set(nullptr);
        }
        else if (opened && inPlace) attempt([&] { announce(false); });
        if (auto outer = container.get(); restore && outer && !outer.Child())
            attempt([&] { outer.Child(restore); });
        auto owner = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
        if (owner && !owner->closing)
        {
            if (layer && !transplanted && !XamlRoot() && !visual_parent()) attempt([&] { XamlRoot(root); });
            if (prior && prior.XamlRoot() == root && prior.FocusState() == Xaml::FocusState::Unfocused)
                attempt([&] { prior.Focus(Xaml::FocusState::Programmatic); });
        }
        previousFocus = {};
        ownerRoot = {};
        InvalidateMeasure();
        if (opened) attempt([&] { Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Hide, self()); });
        if (!error)
        {
            attempt([&]
            {
                raise<DialogHandler<Controls::ContentDialogClosedEventArgs>>(L"Microsoft.UI.Xaml.Controls.ContentDialog.Closed",
                    value, make<ContentDialogClosedEventArgs>(result));
            });
        }
        clicking = closing = ending = finishing = opened = inPlace = transplanted = false;
        pending.reset();
        request->error = error;
        request->result = result;
        request->ready = true;
        if (auto resume = std::exchange(request->resume, {})) resume.resume();
    }

    void ContentDialog::changing_root(bool live)
    {
        if (!live && pending && !finishing && (inPlace || transplanted || !popup.get())) finish(Result::None);
        ContentControl::changing_root(live);
    }
}
