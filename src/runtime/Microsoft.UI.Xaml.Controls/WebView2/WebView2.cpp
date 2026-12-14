// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WebView2/WebView2.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WebView2/CoreWebView2InitializedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include <winrt/Microsoft.Web.WebView2.Core.h>
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include <winrt/Windows.Globalization.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        constexpr auto closedMessage = L"Cannot create CoreWebView2 for Closed WebView2 element.";
        constexpr auto missingMessage = L"Failed because a valid CoreWebView2 is not present. Make sure one was created, "
            L"for example by calling EnsureCoreWebView2Async() API.";
    }

    // IAsyncAction allows one completion handler. Each concurrent Ensure call
    // waits independently and returns to its own originating apartment.
    struct WebView2::Creation
    {
        handle done{ check_pointer(CreateEventW(nullptr, TRUE, FALSE, nullptr)) };
    };

    struct WebView2::Subscriptions
    {
        web::CoreWebView2::NavigationStarting_revoker starting;
        web::CoreWebView2::NavigationCompleted_revoker completed;
        web::CoreWebView2::SourceChanged_revoker source;
        web::CoreWebView2::WebMessageReceived_revoker message;
        web::CoreWebView2::ProcessFailed_revoker failure;
        web::CoreWebView2Controller::MoveFocusRequested_revoker focus;
        web::CoreWebView2CompositionController::CursorChanged_revoker cursor;
    };

    WebView2::WebView2()
    {
        initialize(ManipulationModeDescriptor, box_value(Input::ManipulationModes::None));
        FlowDirection(Xaml::FlowDirection::LeftToRight);
        IsTabStop(true);
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get(); view && view->IsLoaded()) view->attach();
        });
        Unloaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get(); view && !view->IsLoaded()) view->detach(false);
        });
        GettingFocus([weak = get_weak()](auto const&, Input::GettingFocusEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->focusReason = FocusReason::Programmatic;
                if (args.InputDevice() == Input::FocusInputDeviceKind::Keyboard)
                {
                    if (args.Direction() == Input::FocusNavigationDirection::Next) view->focusReason = FocusReason::Next;
                    if (args.Direction() == Input::FocusNavigationDirection::Previous) view->focusReason = FocusReason::Previous;
                }
            }
        });
        ActualThemeChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->update_background();
        });
    }

    WebView2::~WebView2()
    {
        try { shutdown(true); } catch (...) {}
    }

    void WebView2::replacing(Property const& key, Object const& previous, Object const& next)
    {
        if ((&key == &CanGoBackDescriptor || &key == &CanGoForwardDescriptor) && !writingHistory)
            throw hresult_invalid_argument();
        if (&key == &ManipulationModeDescriptor && unbox_value<Input::ManipulationModes>(next) != Input::ManipulationModes::None)
            throw hresult_invalid_argument(L"WebView2.ManipulationMode must be None.");
        if (&key == &SourceDescriptor && next && closed) throw hresult_error(RO_E_CLOSED, closedMessage);
        FrameworkElement::replacing(key, previous, next);
    }

    void WebView2::replaced(Property const& key, Object const& previous, Object const& next)
    {
        FrameworkElement::replaced(key, previous, next);
        if (&key == &SourceDescriptor)
        {
            auto uri = next.try_as<Uri>();
            if (!uri) pendingUri = nullptr;
            else if (uri.RawUri() != updatingUri)
            {
                if (m_coreWebView && !creating) navigate_source(uri);
                else
                {
                    pendingUri = uri;
                    if (!creating) EnsureCoreWebView2Async();
                }
            }
        }
        else if (&key == &DefaultBackgroundColorDescriptor && controller)
        {
            while_open([&] { controller.DefaultBackgroundColor(DefaultBackgroundColor()); });
            update_background();
        }
        else if (&key == &VisibilityDescriptor) synchronize();
    }

    WebView2::Action WebView2::EnsureCoreWebView2Async()
    {
        return EnsureCoreWebView2Async(nullptr, nullptr);
    }

    WebView2::Action WebView2::EnsureCoreWebView2Async(Environment environment)
    {
        return EnsureCoreWebView2Async(environment, nullptr);
    }

    WebView2::Action WebView2::EnsureCoreWebView2Async(Environment environment, Options controllerOptions)
    {
        tracking.check_thread();
        auto lifetime = get_strong();
        if (closed) throw hresult_error(RO_E_CLOSED, closedMessage);
        if (auto active = creating; active && !m_coreWebView)
        {
            apartment_context ui;
            co_await resume_on_signal(active->done.get());
            co_await ui;
            if (closed) throw hresult_error(RO_E_CLOSED, closedMessage);
            if (!m_coreWebView) co_return;
        }
        if (m_coreWebView)
        {
            if (environment || controllerOptions)
            {
                if (m_coreWebViewEnvironment != environment)
                    throw hresult_invalid_argument(L"WebView2 was already initialized with a different CoreWebView2Environment.");
                if (options != controllerOptions)
                    throw hresult_invalid_argument(L"WebView2 was already initialized with different CoreWebView2ControllerOptions.");
            }
            co_return;
        }

        creating = std::make_shared<Creation>();
        struct Finish
        {
            std::shared_ptr<Creation>& current;
            ~Finish() { auto finished = std::exchange(current, {}); SetEvent(finished->done.get()); }
        } finish{ creating };

        hresult result{};
        try
        {
            warning(false);
            if (!environment && recovering) environment = m_coreWebViewEnvironment;
            if (!environment)
            {
                web::CoreWebView2EnvironmentOptions settings;
                auto languages = winrt::Windows::Globalization::ApplicationLanguages::Languages();
                if (languages.Size()) settings.Language(languages.GetAt(0));
                environment = co_await Environment::CreateWithOptionsAsync(L"", L"", settings);
            }
            if (closed) throw hresult_error(RO_E_CLOSED, closedMessage);
            parentWindow = parent_window();
            auto window = web::CoreWebView2ControllerWindowReference::CreateFromWindowHandle(reinterpret_cast<uint64_t>(parentWindow));
            auto create = controllerOptions ? environment.CreateCoreWebView2CompositionControllerAsync(window, controllerOptions)
                                            : environment.CreateCoreWebView2CompositionControllerAsync(window);
            auto composition = co_await create;
            auto browser = composition.as<web::CoreWebView2Controller>();
            if (closed)
            {
                browser.Close();
                throw hresult_error(RO_E_CLOSED, closedMessage);
            }
            m_coreWebViewEnvironment = environment;
            options = controllerOptions;
            controller = browser;
            m_coreWebViewCompositionController = composition;
            controller.IsVisible(false);
            controller.DefaultBackgroundColor(DefaultBackgroundColor());
            controller.ShouldDetectMonitorScaleChanges(false);
            m_coreWebView = controller.CoreWebView2();
            subscribe();
            recovering = false;
        }
        catch (...)
        {
            result = to_hresult();
            if (closed) throw;
            reset_controller(false);
        }

        fire<Controls::CoreWebView2InitializedEventArgs>(L"Microsoft.UI.Xaml.Controls.WebView2.CoreWebView2Initialized",
            make<CoreWebView2InitializedEventArgs>(result));
        if (closed) co_return;
        if (!m_coreWebView) pendingUri = nullptr;
        if (result == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)) warning(true);
        if (m_coreWebView)
        {
            attach();
            if (auto uri = std::exchange(pendingUri, nullptr); uri && m_coreWebView) navigate_source(uri);
        }
    }

    void WebView2::subscribe()
    {
        auto weak = get_weak();
        auto events = std::make_shared<Subscriptions>();
        events->starting = m_coreWebView.NavigationStarting(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                view->update_source();
                view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.NavigationStarting", args);
            }
        });
        events->source = m_coreWebView.SourceChanged(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->update_source();
        });
        events->completed = m_coreWebView.NavigationCompleted(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                view->update_source();
                view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.NavigationCompleted", args);
            }
        });
        events->message = m_coreWebView.WebMessageReceived(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.WebMessageReceived", args);
        });
        events->failure = m_coreWebView.ProcessFailed(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                if (auto owner = view->host(); owner && owner->focused.get() == view->self()) owner->navigate(false);
                if (args.ProcessFailedKind() == web::CoreWebView2ProcessFailedKind::BrowserProcessExited)
                {
                    view->recovering = true;
                    view->reset_controller(false);
                }
                view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.CoreProcessFailed", args);
            }
        });
        events->focus = controller.MoveFocusRequested(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                args.Handled(true);
                auto reason = args.Reason();
                if (reason != FocusReason::Next && reason != FocusReason::Previous) return;
                auto owner = view->host();
                if (!owner || owner->focused.get() != view->self()) return;
                if (!owner->navigate(reason == FocusReason::Previous) || owner->focused.get() == view->self())
                {
                    view->focusReason = reason;
                    view->pendingFocus = true;
                    view->move_focus();
                }
            }
        });
        events->cursor = m_coreWebViewCompositionController.CursorChanged(auto_revoke, [weak](auto const& sender, auto const&)
        {
            if (auto view = weak.get())
            {
                using Cursor = winrt::Windows::UI::Core::CoreCursorType;
                using Shape = UI::Input::InputSystemCursorShape;
                auto cursor = sender.Cursor();
                // InputSystemCursorShape preserves the CoreCursorType values except Custom.
                auto shape = cursor && cursor.Type() != Cursor::Custom ? static_cast<Shape>(cursor.Type()) : Shape::Arrow;
                view->ProtectedCursor(UI::Input::InputSystemCursor::Create(shape));
            }
        });
        subscriptions = events;
        register_drag();
    }

    void WebView2::update_source()
    {
        if (!m_coreWebView) return;
        while_open([&]
        {
            auto address = m_coreWebView.Source();
            if (!address.empty())
            {
                // Do not turn the reflected Source change into a second navigation.
                struct Reset { hstring& value; ~Reset() { value.clear(); } } reset{ updatingUri };
                updatingUri = address;
                Source(Uri(address));
            }
            update_history();
        });
    }

    void WebView2::update_history()
    {
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ writingHistory };
        writingHistory = true;
        CanGoBack(m_coreWebView && m_coreWebView.CanGoBack());
        CanGoForward(m_coreWebView && m_coreWebView.CanGoForward());
    }

    void WebView2::navigate_source(Uri const& uri)
    {
        while_open([&] { m_coreWebView.Navigate(uri.AbsoluteUri()); });
    }

    WebView2::Script WebView2::ExecuteScriptAsync(hstring javascriptCode)
    {
        auto lifetime = get_strong();
        auto core = CoreWebView2();
        if (!core) throw hresult_illegal_method_call(hstring(L"ExecuteScriptAsync(): ") + missingMessage);
        try { co_return co_await core.ExecuteScriptAsync(javascriptCode); }
        catch (hresult_error const& error)
        {
            if (error.code() != HRESULT_FROM_WIN32(ERROR_INVALID_STATE)) throw;
        }
        co_return hstring{};
    }

    void WebView2::Reload()
    {
        if (!CoreWebView2()) throw hresult_illegal_method_call(hstring(L"Reload(): ") + missingMessage);
        while_open([&] { m_coreWebView.Reload(); });
    }

    void WebView2::NavigateToString(hstring const& html)
    {
        if (!CoreWebView2()) throw hresult_illegal_method_call(hstring(L"NavigateToString(): ") + missingMessage);
        while_open([&] { m_coreWebView.NavigateToString(html); });
    }

    void WebView2::GoBack()
    {
        if (CoreWebView2() && CanGoBack()) while_open([&] { m_coreWebView.GoBack(); });
    }

    void WebView2::GoForward()
    {
        if (CoreWebView2() && CanGoForward()) while_open([&] { m_coreWebView.GoForward(); });
    }

    void WebView2::class_GotFocus(Xaml::RoutedEventArgs const&)
    {
        pendingFocus = true;
        move_focus();
    }

    void WebView2::class_LostFocus(Xaml::RoutedEventArgs const&)
    {
        pendingFocus = false;
    }

    void WebView2::move_focus()
    {
        if (!controller || !pendingFocus) return;
        while_open([&]
        {
            if (!controller.IsVisible()) return;
            pendingFocus = false;
            try { controller.MoveFocus(focusReason); }
            catch (hresult_invalid_argument const&) {}
        });
    }

    void WebView2::reset_controller(bool final)
    {
        subscriptions.reset();
        revoke_drag();
        detach(final);
        m_coreWebView = nullptr;
        m_coreWebViewCompositionController = nullptr;
        if (auto old = std::exchange(controller, nullptr))
            while_open([&] { old.Close(); });
        if (temporary) DestroyWindow(std::exchange(temporary, nullptr));
        parentWindow = nullptr;
        ResetMouseInputState();
        m_hasTouchCapture.clear();
        m_hasMouseCapture = m_hasPenCapture = m_isMouseLeaveNeeded = false;
        if (!final)
        {
            ReleasePointerCaptures();
            ProtectedCursor(nullptr);
            update_history();
        }
    }

    void WebView2::shutdown(bool final)
    {
        if (std::exchange(closed, true)) return;
        pendingUri = nullptr;
        reset_controller(final);
        options = nullptr;
        m_coreWebViewEnvironment = nullptr;
        if (!final) warning(false);
    }

    void WebView2::Close()
    {
        tracking.check_thread();
        shutdown(false);
    }

    WebView2::Visuals WebView2::children()
    {
        if (auto message = missingRuntime.get()) return { message };
        return {};
    }

    void WebView2::warning(bool show)
    {
        if (auto old = missingRuntime.get())
        {
            orphan(old);
            missingRuntime.set(nullptr);
            InvalidateMeasure();
        }
        if (!show) return;
        Controls::TextBlock text;
        text.Text(bar_resource(L"WarningSuitableWebView2NotFound",
            L"A suitable version of Microsoft Edge WebView2 Runtime was not detected. "));
        text.Inlines().Append(Documents::LineBreak());
        Documents::Run label;
        label.Text(bar_resource(L"DownloadWebView2Runtime", L"Download and install WebView2 Runtime"));
        Documents::Hyperlink link;
        link.Inlines().Append(label);
        link.NavigateUri(Uri(L"https://aka.ms/winui3/webview2download/"));
        text.Inlines().Append(link);
        missingRuntime.set(text);
        adopt(text);
        InvalidateMeasure();
    }
}
