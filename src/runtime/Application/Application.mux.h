// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Application.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ViewApplication;
    struct Application : generated::ApplicationT<Application, Xaml::IApplicationFeature_UwpSupportApi,
        Xaml::IApplicationOverridesFeature_UwpSupportApi>
    {
        using App = Xaml::Application;
        using Uri = winrt::Windows::Foundation::Uri;
        using Object = mux::runtime::Object;

        template<class Base> struct Factory : Base
        {
            App CreateInstance(Object const& outer, Object& inner)
            {
                auto instance = Base::CreateInstance(outer, inner);
                Application::attach(instance);
                return instance;
            }
        };

        static App Current();
        static bool unhandled(hresult, hstring const&);
        static void Start(Xaml::ApplicationInitializationCallback const&);
        static void LoadComponent(Object const&, Uri const&, Controls::Primitives::ComponentResourceLocation = {});
        static void attach(App const&);
        static void initialize_island();
        static Hosting::WindowsXamlManager initialize_view(ViewApplication&, bool main);
        static void shutdown();
        static Xaml::ResourceDictionary system_resources();
        Application();
        void Exit();
        Xaml::ResourceDictionary Resources();
        void Resources(Xaml::ResourceDictionary const&);
        Xaml::DebugSettings DebugSettings();
        Xaml::ApplicationTheme RequestedTheme() { return theme; }
        void RequestedTheme(Xaml::ApplicationTheme const&);
        Xaml::FocusVisualKind FocusVisualKind() { return m_FocusVisualKind; }
        void FocusVisualKind(Xaml::FocusVisualKind const& value) { m_FocusVisualKind = value; }
        Xaml::FocusVisualKind m_FocusVisualKind{ Xaml::FocusVisualKind::HighVisibility };
        Xaml::ApplicationHighContrastAdjustment HighContrastAdjustment() { return m_HighContrastAdjustment; }
        void HighContrastAdjustment(Xaml::ApplicationHighContrastAdjustment const& value) { m_HighContrastAdjustment = value; }
        Xaml::ApplicationHighContrastAdjustment m_HighContrastAdjustment{ Xaml::ApplicationHighContrastAdjustment::Auto };
        Xaml::ApplicationRequiresPointerMode RequiresPointerMode() { return m_RequiresPointerMode; }
        void RequiresPointerMode(Xaml::ApplicationRequiresPointerMode const& value) { m_RequiresPointerMode = value; }
        Xaml::ApplicationRequiresPointerMode m_RequiresPointerMode{};
        Xaml::DispatcherShutdownMode DispatcherShutdownMode() { return m_DispatcherShutdownMode; }
        void DispatcherShutdownMode(Xaml::DispatcherShutdownMode const& value) { m_DispatcherShutdownMode = value; }
        Xaml::DispatcherShutdownMode m_DispatcherShutdownMode{};

        void OnLaunched(Xaml::LaunchActivatedEventArgs const&) {}
        void OnWindowCreated(Xaml::WindowCreatedEventArgs const&) {}
        void OnActivated(winrt::Windows::ApplicationModel::Activation::IActivatedEventArgs const&) {}
        void OnFileActivated(winrt::Windows::ApplicationModel::Activation::FileActivatedEventArgs const&) {}
        void OnSearchActivated(winrt::Windows::ApplicationModel::Activation::SearchActivatedEventArgs const&) {}
        void OnShareTargetActivated(winrt::Windows::ApplicationModel::Activation::ShareTargetActivatedEventArgs const&) {}
        void OnFileOpenPickerActivated(winrt::Windows::ApplicationModel::Activation::FileOpenPickerActivatedEventArgs const&) {}
        void OnFileSavePickerActivated(winrt::Windows::ApplicationModel::Activation::FileSavePickerActivatedEventArgs const&) {}
        void OnCachedFileUpdaterActivated(winrt::Windows::ApplicationModel::Activation::CachedFileUpdaterActivatedEventArgs const&) {}
        void OnBackgroundActivated(winrt::Windows::ApplicationModel::Activation::BackgroundActivatedEventArgs const&) {}

        Xaml::ApplicationTheme theme{};
        Xaml::ResourceDictionary resources{ nullptr };
        Xaml::DebugSettings settings{ nullptr };
    };
}
