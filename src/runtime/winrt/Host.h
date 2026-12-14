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

    namespace input = winrt::Microsoft::UI::Input;
    using Point = winrt::Windows::Foundation::Point;
    using Modifiers = winrt::Windows::System::VirtualKeyModifiers;
    using Pointer = xaml::Input::Pointer;
    using Points = std::vector<input::PointerPoint>;
    Visuals route(Visual);
    enum class PointerAction { Enter, Move, Down, Up, Exit, Cancel, Lost, Wheel };
    struct PointerState
    {
        Pointer pointer{ nullptr };
        winrt::weak_ref<Visual> captured, over, pressed;
        winrt::weak_ref<xaml::Controls::Primitives::FlyoutBase> dismissedFlyout;
        Points samples;
        Point start{};
        bool right{}, moved{}, holding{}, holdHandled{};
        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer holdTimer{ nullptr };
        Modifiers modifiers{};
    };
    struct PointerConnection;
    input::PointerPoint pointer_point(uint32_t, input::PointerDeviceType, Point, bool, PointerAction, int wheel = 0, bool right = false);
    using Container = winrt::Microsoft::UI::Composition::ContainerVisual;
    struct DrawingDevice;
    struct GeometryFactory;
    struct Surface
    {
        int width{}, height{};
        double scale{ 1 }, scaleY{ 1 };
        using Color = winrt::Windows::UI::Color;
        struct Stop { float offset; Color color; };
        enum class Layer { Outer, Inner, Border };
        struct Fill
        {
            Rect bounds;
            Color color{};
            xaml::Thickness thickness{};
            xaml::CornerRadius corners{};
            Layer layer{};
            Point start{}, end{};
            std::vector<Stop> stops;
            Affine transform{ Affine::Identity() };
            std::optional<Rect> clip;
            xaml::Media::GradientSpreadMethod spread{};
            // Capture only immutable drawing data, never the control or its event handlers.
            std::function<void(ID2D1RenderTarget*, ID2D1Brush*)> draw;
            Point radii{};
            winrt::Microsoft::UI::Composition::CompositionLinearGradientBrush animated{ nullptr };
            winrt::Microsoft::UI::Composition::CompositionColorSpace interpolation{};
            std::function<winrt::com_ptr<ID2D1Brush>(ID2D1RenderTarget*)> image;
            winrt::Microsoft::UI::Composition::CompositionBrush composition{ nullptr };
            float compositionOpacity{ 1 };
            bool rounded() const { return corners.TopLeft || corners.TopRight || corners.BottomRight || corners.BottomLeft; }
        };
        Affine transform{ Affine::Identity() };
        std::optional<Rect> clip;
        std::vector<Fill> fills;
        std::vector<uint32_t> pixels;
        std::shared_ptr<DrawingDevice> device;
        std::shared_ptr<GeometryFactory> geometryFactory;
        winrt::Microsoft::UI::Composition::CompositionGraphicsDevice graphics{ nullptr };
        winrt::Microsoft::UI::Composition::CompositionBrush drawing_brush(Fill const&);
        void ensure_device();
        void discard_device();
        void rasterize();
        Container container{ nullptr };
        float originX{}, originY{};
        void fill(Rect const&, xaml::Media::Brush const&, double opacity);
        void box(Rect const&, xaml::Media::Brush const&, xaml::Media::Brush const&, xaml::Thickness const&, double,
            xaml::CornerRadius const&, xaml::Controls::BackgroundSizing);
        void shape(Fill, xaml::Media::Brush const&, double);
        void submit(Fill);
        void compose(Fill const&);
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
        bool character(char16_t, winrt::Windows::UI::Core::CorePhysicalKeyStatus status = {});
        bool key(Key, bool down, winrt::Windows::UI::Core::CorePhysicalKeyStatus status = {});
        void pointer(PointerAction, float x, float y, int wheel = 0);
        bool pointer(PointerAction, Points, Modifiers = {});
        void listen(std::weak_ptr<Host>, winrt::Microsoft::UI::Content::ContentIsland const&);
        void cursor(input::InputCursor const&);
        bool navigate(bool reverse, bool entering = false);
        bool focus(Visual, xaml::FocusState,
            xaml::Input::FocusNavigationDirection direction = xaml::Input::FocusNavigationDirection::None);
        bool focusChanging{};
        void leaving(Visual const&);
        bool capture(Visual const&, Pointer const&);
        void release_capture(Visual const&, Pointer const& = nullptr);
        void update_captures(Visual const&);
        struct Overlay
        {
            xaml::Controls::Primitives::FlyoutBase flyout;
            xaml::Controls::Control presenter;
            winrt::weak_ref<Visual> previous;
            void draw(Surface&, Size) const;
        };
        std::vector<Overlay> overlays;
        std::map<uint32_t, std::shared_ptr<PointerState>> pointers;
        winrt::weak_ref<Visual> lastTap;
        input::PointerDeviceType lastTapDevice{};
        Point lastTapPoint{};
        uint64_t lastTapTime{};
        bool context(Visual const&, std::optional<Point> const& = std::nullopt);
        std::shared_ptr<PointerConnection> connection;
        bool message(UINT, WPARAM, LPARAM);

        HWND window{};
        xaml::XamlRoot root{ nullptr };
        Surface frame;
        Container composition{ nullptr };
        std::function<void()> requestFrame;
        winrt::weak_ref<Visual> focused;
        std::vector<winrt::weak_ref<Visual>> entering;
        bool dirty{ true }, rendering{}, closing{};
        std::shared_ptr<AutomationConnection> automation;
    };
}
