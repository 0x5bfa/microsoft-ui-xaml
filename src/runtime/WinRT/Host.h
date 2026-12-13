// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    using Size = winrt::Windows::Foundation::Size;
    using Rect = winrt::Windows::Foundation::Rect;
    using Key = winrt::Windows::System::VirtualKey;
    using Visual = xaml::UIElement;
    using Visuals = std::vector<Visual>;

    enum class PointerAction { Enter, Move, Down, Up, Exit, Cancel, Lost };
    using Container = winrt::Microsoft::UI::Composition::ContainerVisual;
    struct DrawingDevice;
    struct Surface
    {
        int width{}, height{};
        double scale{ 1 }, scaleY{ 1 };
        struct Fill { Rect bounds; winrt::Windows::UI::Color color; };
        std::vector<Fill> fills;
        std::vector<uint32_t> pixels;
        std::shared_ptr<DrawingDevice> device;
        void discard_device();
        void rasterize();
        Container container{ nullptr };
        float originX{}, originY{};
        void fill(Rect const&, xaml::Media::Brush const&, double opacity);
        void box(Rect const&, xaml::Media::Brush const&, xaml::Media::Brush const&, xaml::Thickness const&, double);
    };

    struct AutomationConnection;
    std::shared_ptr<AutomationConnection> attach_automation(HWND, xaml::XamlRoot const&);
    void detach_automation(std::shared_ptr<AutomationConnection>&);
    void automation_disconnected(Visual const&);

    // Each window owns its frame, focus and capture. The root never owns its host.
    struct Host
    {
        explicit Host(Size size, HWND window = nullptr, double scale = 1);
        Host(Host const&) = delete;
        ~Host();
        void close();
        void content(Visual const&);
        void resize(Size size, double scale = 1);
        void invalidate();
        void render();
        void key(Key value, bool down);
        void pointer(PointerAction, float x, float y);
        bool focus(Visual const&, xaml::FocusState);
        void leaving(Visual const&);
        void capture(Visual const& value);
        void release_capture();
        xaml::Input::Pointer mouse{ nullptr };
        bool message(UINT, WPARAM, LPARAM);

        HWND window{};
        xaml::XamlRoot root{ nullptr };
        Surface frame;
        Container composition{ nullptr };
        std::function<void()> requestFrame;
        winrt::weak_ref<Visual> focused, captured, over, pressed;
        bool dirty{ true }, rendering{}, closing{};
        std::shared_ptr<AutomationConnection> automation;
    };
}
