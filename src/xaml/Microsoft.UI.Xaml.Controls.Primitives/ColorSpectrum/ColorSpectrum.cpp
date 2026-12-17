// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ColorSpectrum/ColorSpectrum.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ColorPicker/ColorChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ColorSpectrumAutomationPeer/ColorSpectrumAutomationPeer.h"
#include <winrt/Windows.System.Threading.h>
#include "xaml/Microsoft.UI.Private.Controls/SpectrumBrush/SpectrumBrush.h"
#include "xaml/Microsoft.UI.Xaml.Shapes/Rectangle/Rectangle.h"
#include "xaml/Microsoft.UI.Xaml.Shapes/Ellipse/Ellipse.h"
#include <numbers>
#include <shcore.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace colorpicker;
    using SpectrumPeer = Automation::Peers::implementation::ColorSpectrumAutomationPeer;
    using Channel = Controls::ColorPickerHsvChannel;
    using Axes = Controls::ColorSpectrumComponents;

    // Use the same two axes for the bitmap, hit testing and positioning the
    // selection ellipse. The third component is preserved during a drag.
    struct ColorSpectrum::Spectrum
    {
        struct Axis
        {
            double Hsv::* member;
            double low, high;
            bool reverse;

            double position(Hsv const& hsv) const
            {
                double p = low == high ? 0. : std::clamp((hsv.*member - low) / (high - low), 0., 1.);
                return reverse ? 1. - p : p;
            }

            void set(Hsv& hsv, double p) const
            {
                hsv.*member = std::lerp(low, high, reverse ? 1. - p : p);
            }

            bool operator==(Axis const&) const = default;
        };

        Axis first, second;
        Channel third;
        bool ring, mirrored;
        bool operator==(Spectrum const&) const = default;

        Hsv sample(double x, double y, Hsv hsv) const
        {
            if (mirrored) x = 1. - x;
            if (ring)
            {
                // Project points outside the ring to its edge.
                double r = std::min(1., std::hypot(2 * x - 1, 2 * y - 1));
                double theta = std::atan2(.5 - y, .5 - x) * 180. / std::numbers::pi + 180.;
                first.set(hsv, std::floor(theta) / 360.);
                second.set(hsv, 1. - r);
            }
            else
            {
                first.set(hsv, std::clamp(x, 0., 1.));
                second.set(hsv, std::clamp(y, 0., 1.));
            }
            return hsv;
        }

        std::pair<double, double> position(Hsva color) const
        {
            Hsv hsv{ color.x, color.y, color.z };
            auto x = first.position(hsv);
            auto y = second.position(hsv);
            if (ring)
            {
                auto theta = x * 2 * std::numbers::pi;
                auto radius = .5 * (1. - y);
                x = .5 + std::cos(theta) * radius;
                y = .5 + std::sin(theta) * radius;
            }
            return { mirrored ? 1. - x : x, y };
        }
    };

    ColorSpectrum::Spectrum ColorSpectrum::parameters()
    {
        const auto axes = Components();
        const bool hueSaturation = axes == Axes::HueSaturation || axes == Axes::SaturationHue;
        Spectrum::Axis hue{ &Hsv::h, double(MinHue()), double(std::max(MinHue(), MaxHue())), false };
        Spectrum::Axis saturation{ &Hsv::s, MinSaturation() / 100., std::max(MinSaturation(), MaxSaturation()) / 100., hueSaturation };
        Spectrum::Axis value{ &Hsv::v, MinValue() / 100., std::max(MinValue(), MaxValue()) / 100., true };
        const bool ring = Shape() == ColorSpectrumShape::Ring;
        const bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        switch (axes)
        {
        case Axes::HueValue: return { hue, value, Channel::Saturation, ring, rtl };
        case Axes::ValueHue: return { value, hue, Channel::Saturation, ring, rtl };
        case Axes::HueSaturation: return { hue, saturation, Channel::Value, ring, rtl };
        case Axes::SaturationHue: return { saturation, hue, Channel::Value, ring, rtl };
        case Axes::SaturationValue: return { saturation, value, Channel::Hue, ring, rtl };
        case Axes::ValueSaturation: return { value, saturation, Channel::Hue, ring, rtl };
        default: throw hresult_invalid_argument();
        }
    }

    struct ColorSpectrum::Bitmap
    {
        Spectrum map;
        uint32_t size;
        std::vector<std::vector<uint32_t>> layers;
        bool ready{};
    };

    void ColorSpectrum::cancel()
    {
        ++generation;
        if (work && work.Status() == winrt::Windows::Foundation::AsyncStatus::Started) work.Cancel();
        work = nullptr;
        bitmap.reset();
        surfaces.clear();
    }

    void ColorSpectrum::changing_root(bool live)
    {
        if (!live)
        {
            cancel();
            release();
            if (auto tooltip = tip.get()) tooltip.IsOpen(false);
        }
        Control::changing_root(live);
    }

    void ColorSpectrum::generate(Spectrum const& map, uint32_t size)
    {
        cancel();
        auto frame = std::make_shared<Bitmap>();
        frame->map = map;
        frame->size = size;
        bitmap = frame;

        // One plane at full brightness for hue/saturation, two saturation
        // endpoints for hue/value, or the six hue sextants for saturation/value.
        // A change of the slider only changes the blend of the cached planes.
        using Action = winrt::Windows::Foundation::IAsyncAction;
        using Status = winrt::Windows::Foundation::AsyncStatus;
        auto render = [frame, map, size](Action const& action)
        {
            auto count = map.third == Channel::Value ? 1u : map.third == Channel::Saturation ? 2u : 6u;
            frame->layers.resize(count);
            for (auto& layer : frame->layers) layer.resize(size_t(size) * size);
            for (uint32_t y = 0; y < size; ++y)
            {
                if (action && action.Status() == Status::Canceled) return;
                for (uint32_t x = 0; x < size; ++x)
                {
                    double u = map.ring ? (x + .5) / size : double(x) / (size - 1);
                    double v = map.ring ? (y + .5) / size : double(y) / (size - 1);
                    if (map.ring && std::hypot(u - .5, v - .5) > .5) continue;
                    auto hsv = map.sample(u, v, { 0, 0, 1 });
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        if (map.third == Channel::Hue) hsv.h = i * 60.;
                        if (map.third == Channel::Saturation) hsv.s = double(i);
                        auto rgb = HsvToRgb(hsv);
                        auto byteValue = [](double value) { return static_cast<uint32_t>(std::round(value * 255)); };
                        frame->layers[i][size_t(y) * size + x] =
                            0xff000000u | (byteValue(rgb.r) << 16) | (byteValue(rgb.g) << 8) | byteValue(rgb.b);
                    }
                }
            }
        };

        auto queue = DispatcherQueue();
        if (!queue || size <= 64)
        {
            render(nullptr);
            complete();
            return;
        }

        work = winrt::Windows::System::Threading::ThreadPool::RunAsync(render);
        work.Completed([weak = get_weak(), queue, version = generation](Action const&, Status status)
        {
            if (status != Status::Completed) return;
            queue.TryEnqueue([weak, version]
            {
                if (auto owner = weak.get(); owner && owner->generation == version)
                {
                    owner->work = nullptr;
                    owner->complete();
                    if (auto root = owner->host()) root->invalidate();
                }
            });
        });
    }

    void ColorSpectrum::complete()
    {
        auto frame = bitmap;
        frame->ready = true;
        if (!rectangle.get() && !ellipse.get()) return;
        if (!Xaml::Media::CompositionTarget::GetCompositorForCurrentThread()) return;

        // WIC accepts top-down, uncompressed BGRA bitmaps. SHCreateMemStream
        // copies the bytes, so no asynchronous reader retains a stack buffer.
        const uint32_t offset = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
        auto bytes = frame->size * frame->size * 4;
        std::vector<uint8_t> encoded(offset + bytes);
        BITMAPFILEHEADER file{ 0x4D42, offset + bytes, 0, 0, offset };
        BITMAPINFOHEADER info{};
        info.biSize = sizeof(info);
        info.biWidth = static_cast<LONG>(frame->size);
        info.biHeight = -info.biWidth;
        info.biPlanes = 1;
        info.biBitCount = 32;
        info.biSizeImage = bytes;
        std::memcpy(encoded.data(), &file, sizeof(file));
        std::memcpy(encoded.data() + sizeof(file), &info, sizeof(info));
        for (auto const& layer : frame->layers)
        {
            std::memcpy(encoded.data() + offset, layer.data(), bytes);
            com_ptr<::IStream> memory;
            memory.attach(SHCreateMemStream(encoded.data(), static_cast<UINT>(encoded.size())));
            if (!memory) throw std::bad_alloc();
            using Stream = winrt::Windows::Storage::Streams::IRandomAccessStream;
            Stream stream{ nullptr };
            check_hresult(CreateRandomAccessStreamOverStream(memory.get(), BSOS_DEFAULT, guid_of<Stream>(), put_abi(stream)));
            auto surface = std::make_unique<mux::runtime::tracker_ref<Media::LoadedImageSurface>>(tracking);
            surface->set(Media::LoadedImageSurface::StartLoadFromStream(stream));
            surfaces.push_back(std::move(surface));
        }
        assign_brush();
    }

    void ColorSpectrum::assign_brush()
    {
        if (surfaces.empty() || !bitmap || bitmap->map != parameters()) return;
        auto hsv = HsvColor();
        double amount = bitmap->map.third == Channel::Hue ? std::clamp(hsv.x / 60., 0., 6.) :
            bitmap->map.third == Channel::Saturation ? std::clamp(double(hsv.y), 0., 1.) : 1.;
        auto first = surfaces.size() == 6 ? static_cast<size_t>(amount) % 6 : 0;
        auto brush = make<UI::Private::Controls::implementation::SpectrumBrush>();
        brush.MaxSurfaceOpacity(surfaces.size() == 6 ? amount - std::floor(amount) : amount);
        brush.MinSurface(surfaces[first]->get());
        brush.MaxSurface(surfaces[(first + 1) % surfaces.size()]->get());
        if (auto part = rectangle.get()) part.Fill(brush);
        if (auto part = ellipse.get()) part.Fill(brush);
    }

    // The software renderer uses the fallback color of a composition brush.
    // Give the built-in template parts the same cached pixels as Composition
    // so a RenderTargetBitmap of the individual shape also sees the spectrum.
    template<class Base>
    struct ColorSpectrum::SpectrumPart : Base
    {
        explicit SpectrumPart(weak_ref<ColorSpectrum> const& owner) : spectrum(owner) {}

        void paint(mux::runtime::Surface& surface, mux::runtime::Rect const& rect, double opacity) override
        {
            auto color = spectrum.get();
            auto brush = this->Fill().template try_as<UI::Private::Controls::SpectrumBrush>();
            if (color && brush && color->bitmap && color->bitmap->ready)
                color->paint_layers(surface, rect, opacity * brush.Opacity(), brush.MaxSurfaceOpacity());
            else
                Base::paint(surface, rect, opacity);
        }

        weak_ref<ColorSpectrum> spectrum;
    };

    void ColorSpectrum::paint(Surface& surface, Rect const& rect, double opacity)
    {
        Control::paint(surface, rect, opacity);
        float length = std::min(rect.Width, rect.Height);
        if (length <= 0) return;
        auto map = parameters();
        auto size = static_cast<uint32_t>(std::clamp(std::round(length * surface.scale), 2., 4096.));
        if (!bitmap || bitmap->size != size || bitmap->map != map) generate(map, size);

        if (Template() || surfaces.empty()) paint_layers(surface, rect, opacity, std::nullopt);
    }

    void ColorSpectrum::paint_layers(Surface& surface, Rect const& rect, double opacity, std::optional<double> weight)
    {
        auto const& map = bitmap->map;
        auto size = bitmap->size;
        float length = std::min(rect.Width, rect.Height);
        auto color = HsvColor();
        double amount = map.third == Channel::Hue ? std::clamp(color.x / 60., 0., 6.) :
            map.third == Channel::Saturation ? std::clamp(double(color.y), 0., 1.) : 0.;
        auto [x, y] = map.position(color);
        auto marker = !weight && !selection.get();
        auto light = SelectionEllipseShouldBeLight();
        auto focused = FocusState() == Xaml::FocusState::Keyboard;
        Surface::Fill fill{ rect };
        fill.draw = [frame = bitmap->ready ? bitmap : nullptr, size, length, rect, opacity, amount, weight, x, y,
            marker, light, focused, large = m_shouldShowLargeSelection, over = m_isPointerOver]
            (ID2D1RenderTarget* target, ID2D1Brush*)
        {
            auto left = (rect.Width - length) / 2;
            auto top = (rect.Height - length) / 2;
            if (frame)
            {
                auto drawLayer = [&](size_t index, float alpha)
                {
                    com_ptr<ID2D1Bitmap> image;
                    auto properties = D2D1::BitmapProperties(D2D1::PixelFormat(
                        DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
                    auto& pixels = frame->layers[index % frame->layers.size()];
                    check_hresult(target->CreateBitmap(D2D1::SizeU(size, size), pixels.data(), size * 4, properties, image.put()));
                    target->DrawBitmap(image.get(), D2D1::RectF(left, top, left + length, top + length), alpha);
                };
                auto first = frame->layers.size() == 6 ? static_cast<size_t>(amount) : 0;
                auto fraction = frame->layers.size() == 1 ? 0. : std::clamp(weight.value_or(amount - first), 0., 1.);
                // Source-over blending must apply the control opacity only once.
                auto overlay = fraction * opacity;
                if (fraction < 1.) drawLayer(first, float((opacity - overlay) / (1. - overlay)));
                if (overlay > 0.) drawLayer(first + 1, float(overlay));
            }
            if (marker)
            {
                auto center = D2D1::Point2F(left + float(x) * length, top + float(y) * length);
                auto stroke = [&](float radius, bool white)
                {
                    com_ptr<ID2D1SolidColorBrush> brush;
                    check_hresult(target->CreateSolidColorBrush(D2D1::ColorF(white ? 0xffffffu : 0u,
                        float(opacity) * (over ? .8f : 1.f)), brush.put()));
                    target->DrawEllipse(D2D1::Ellipse(center, radius, radius), brush.get(), 2);
                };
                auto radius = large ? 23.f : 7.f;
                if (focused) stroke(radius + 2, !light);
                stroke(radius, light);
            }
        };
        surface.submit(std::move(fill));
    }

    ColorSpectrum::Visual ColorSpectrum::default_content()
    {
        Controls::Grid root;
        auto scope = get_self<Xaml::implementation::FrameworkElement>(root.as<Element>());
        scope->scopeRoot = true;
        root.Name(L"LayoutRoot");
        Controls::Grid grid;
        grid.Name(L"SizingGrid");
        grid.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        grid.VerticalAlignment(Xaml::VerticalAlignment::Center);
        grid.Clip(Media::RectangleGeometry{});
        root.Children().Append(grid);
        for (auto name : { L"SpectrumRectangle", L"SpectrumOverlayRectangle", L"SpectrumEllipse", L"SpectrumOverlayEllipse" })
        {
            Shapes::Shape part{ nullptr };
            if (std::wstring_view(name) == L"SpectrumRectangle")
                part = make<SpectrumPart<Shapes::implementation::Rectangle>>(get_weak());
            else if (std::wstring_view(name) == L"SpectrumEllipse")
                part = make<SpectrumPart<Shapes::implementation::Ellipse>>(get_weak());
            else if (std::wstring_view(name).ends_with(L"Ellipse")) part = Shapes::Ellipse{};
            else part = Shapes::Rectangle{};
            part.Name(name);
            part.IsHitTestVisible(false);
            grid.Children().Append(part);
        }
        Controls::Canvas target;
        target.Name(L"InputTarget");
        target.Background(Media::SolidColorBrush(Argb{}));
        grid.Children().Append(target);
        Controls::Grid panel;
        panel.Name(L"SelectionEllipsePanel");
        panel.Width(16);
        panel.Height(16);
        target.Children().Append(panel);
        for (auto name : { L"FocusEllipse", L"SelectionEllipse" })
        {
            Shapes::Ellipse shape;
            shape.Name(name);
            shape.StrokeThickness(2);
            shape.IsHitTestVisible(false);
            panel.Children().Append(shape);
        }
        Controls::ToolTip tooltip;
        tooltip.Name(L"ColorNameToolTip");
        scope->namedObjects[tooltip.Name()] = [weak = make_weak(tooltip)]() -> Object { return weak.get(); };
        tooltip.VerticalOffset(20);
        Controls::ToolTipService::SetToolTip(panel, tooltip);
        return root;
    }

    ColorSpectrum::Peer ColorSpectrum::OnCreateAutomationPeer()
    {
        return make<SpectrumPeer>(self().as<Primitives::ColorSpectrum>());
    }

    void ColorSpectrum::OnApplyTemplate()
    {
        cancel();
        sizingGrid = GetTemplateChild(L"SizingGrid").try_as<Element>();
        inputTarget = GetTemplateChild(L"InputTarget").try_as<Element>();
        rectangle = GetTemplateChild(L"SpectrumRectangle").try_as<Shapes::Rectangle>();
        ellipse = GetTemplateChild(L"SpectrumEllipse").try_as<Shapes::Ellipse>();
        selection = GetTemplateChild(L"SelectionEllipsePanel").try_as<Element>();
        auto tooltip = GetTemplateChild(L"ColorNameToolTip").try_as<Controls::ToolTip>();
        if (!tooltip && selection.get())
            tooltip = Controls::ToolTipService::GetToolTip(selection.get()).try_as<Controls::ToolTip>();
        tip = tooltip;
        if (tooltip) tooltip.Content(box_value(Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(Color())));
        UpdateEllipse();
    }

    ColorSpectrum::Size ColorSpectrum::ArrangeOverride(Size const& size)
    {
        side = std::min(size.Width, size.Height);
        if (auto grid = sizingGrid.get())
        {
            if (grid.Width() != side) grid.Width(side);
            if (grid.Height() != side) grid.Height(side);
            if (auto clip = grid.Clip()) clip.Rect({ 0, 0, float(side), float(side) });
        }
        UpdateEllipse();
        return Control::ArrangeOverride(size);
    }

    ColorSpectrum::Rect ColorSpectrum::GetBoundingRectangle()
    {
        auto target = inputTarget.get();
        return target ? node(target).absolute() : absolute();
    }

    void ColorSpectrum::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &MinHueDescriptor || &key == &MaxHueDescriptor ||
            &key == &MinSaturationDescriptor || &key == &MaxSaturationDescriptor ||
            &key == &MinValueDescriptor || &key == &MaxValueDescriptor)
        {
            auto limit = &key == &MinHueDescriptor || &key == &MaxHueDescriptor ? 359 : 100;
            auto value = unbox_value<int>(next);
            if (value < 0 || value > limit)
                throw hresult_invalid_argument(hstring(key.name) + L" must be between 0 and " + to_hstring(limit) + L".");
        }
    }

    void ColorSpectrum::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ColorDescriptor) m_oldColor = unbox_value<Argb>(old);
        if (&key == &HsvColorDescriptor) m_oldHsvColor = unbox_value<Hsva>(old);
        if (updating) return;
        if (&key == &ColorDescriptor || &key == &HsvColorDescriptor)
        {
            // A picker writes Color while responding to ColorChanged. Only a
            // direct HSV change or user input should raise another event.
            {
                updating = true;
                struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ updating };
                if (&key == &ColorDescriptor)
                {
                    auto color = Color();
                    auto hsv = RgbToHsv(RgbFromColor(color));
                    HsvColor({ float(hsv.h), float(hsv.s), float(hsv.v), color.A / 255.f });
                }
                else
                {
                    auto hsv = HsvColor();
                    m_oldColor = Color();
                    Color(ColorFromRgba(HsvToRgb({ hsv.x, hsv.y, hsv.z }), hsv.w));
                }
            }
            UpdateEllipse();
            assign_brush();
            if (&key == &HsvColorDescriptor) RaiseColorChanged();
        }
        else if (&key == &FlowDirectionDescriptor || key.owner == L"Microsoft.UI.Xaml.Controls.Primitives.ColorSpectrum")
            UpdateEllipse();
    }

    void ColorSpectrum::UpdateColor(Hsv value)
    {
        auto alpha = HsvColor().w;
        m_oldColor = Color();
        m_oldHsvColor = HsvColor();
        {
            updating = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ updating };
            Color(ColorFromRgba(HsvToRgb(value), alpha));
            HsvColor({ float(value.h), float(value.s), float(value.v), alpha });
        }
        UpdateEllipse();
        assign_brush();
        RaiseColorChanged();
    }

    void ColorSpectrum::RaiseColorChanged()
    {
        auto now = Color();
        auto before = m_oldColor;
        auto previous = m_oldHsvColor;
        // HSV can change while one or more RGB components remain zero.
        if (now == before && now.R && now.G && now.B) return;
        using Args = Controls::ColorChangedEventArgs;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Primitives::ColorSpectrum, Args>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.ColorSpectrum.ColorChanged",
            self().as<Primitives::ColorSpectrum>(), make<Controls::implementation::ColorChangedEventArgs>(before, now));
        if (auto tooltip = tip.get()) tooltip.Content(box_value(Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(now)));
        if (auto current = Automation::Peers::FrameworkElementAutomationPeer::FromElement(self()).try_as<Automation::Peers::ColorSpectrumAutomationPeer>())
            get_self<SpectrumPeer>(current)->RaiseValueChanged(before, now, previous, HsvColor());
    }

    void ColorSpectrum::UpdateEllipse()
    {
        if (!applied) return;
        update_state(true);
        if (auto panel = selection.get())
        {
            panel.Visibility(side > 0 ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            auto [x, y] = parameters().position(HsvColor());
            Controls::Canvas::SetLeft(panel, side * x - panel.Width() / 2);
            Controls::Canvas::SetTop(panel, side * y - panel.Height() / 2);
        }
        if (auto tooltip = tip.get(); tooltip && tooltip.IsOpen())
        {
            tooltip.IsEnabled(false);
            tooltip.IsEnabled(true);
        }
    }

    void ColorSpectrum::UpdateColorFromPoint(PointerArgs const& args)
    {
        if (side <= 0) return;
        auto target = inputTarget.get();
        auto point = args.GetCurrentPoint(target ? target.as<Visual>() : self()).Position();
        auto current = HsvColor();
        UpdateColor(parameters().sample(point.X / side, point.Y / side, { current.x, current.y, current.z }));
    }

    void ColorSpectrum::OnPointerPressed(PointerArgs const& args)
    {
        if (pointer || !enabled() || args.Handled()) return;
        Focus(Xaml::FocusState::Pointer);
        pointer = args.Pointer().PointerId();
        auto device = args.Pointer().PointerDeviceType();
        m_shouldShowLargeSelection = device == UI::Input::PointerDeviceType::Pen || device == UI::Input::PointerDeviceType::Touch;
        CapturePointer(args.Pointer());
        UpdateColorFromPoint(args);
        args.Handled(true);
    }

    void ColorSpectrum::OnPointerMoved(PointerArgs const& args)
    {
        if (pointer != args.Pointer().PointerId()) return;
        UpdateColorFromPoint(args);
        args.Handled(true);
    }

    void ColorSpectrum::release()
    {
        if (!pointer) return;
        pointer.reset();
        m_shouldShowLargeSelection = false;
        UpdateEllipse();
    }

    void ColorSpectrum::OnPointerReleased(PointerArgs const& args)
    {
        if (pointer != args.Pointer().PointerId()) return;
        release();
        ReleasePointerCapture(args.Pointer());
        args.Handled(true);
    }

    void ColorSpectrum::OnPointerCanceled(PointerArgs const& args) { OnPointerReleased(args); }
    void ColorSpectrum::OnPointerCaptureLost(PointerArgs const&) { release(); }
    void ColorSpectrum::OnPointerEntered(PointerArgs const& args)
    {
        m_isPointerOver = true;
        update_state(true);
        args.Handled(true);
    }
    void ColorSpectrum::OnPointerExited(PointerArgs const& args)
    {
        m_isPointerOver = false;
        update_state(true);
        args.Handled(true);
    }

    void ColorSpectrum::OnGotFocus(Xaml::RoutedEventArgs const&)
    {
        if (auto tooltip = tip.get()) tooltip.IsOpen(true);
        update_state(true);
    }

    void ColorSpectrum::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        if (auto tooltip = tip.get()) tooltip.IsOpen(false);
        update_state(true);
    }

    void ColorSpectrum::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = winrt::Windows::System::VirtualKey;
        if (!enabled() || args.Handled()) return;
        if (args.Key() != Key::Left &&
            args.Key() != Key::Right &&
            args.Key() != Key::Up &&
            args.Key() != Key::Down)
        {
            Control::OnKeyDown(args);
            return;
        }

        const bool isControlDown = (UI::Input::InputKeyboardSource::GetKeyStateForCurrentThread(Key::Control) & winrt::Windows::UI::Core::CoreVirtualKeyStates::Down) == winrt::Windows::UI::Core::CoreVirtualKeyStates::Down;

        Controls::ColorPickerHsvChannel incrementChannel = Controls::ColorPickerHsvChannel::Hue;

        bool isSaturationValue = false;

        if (args.Key() == Key::Left ||
            args.Key() == Key::Right)
        {
            switch (Components())
            {
            case Controls::ColorSpectrumComponents::HueSaturation:
            case Controls::ColorSpectrumComponents::HueValue:
                incrementChannel = Controls::ColorPickerHsvChannel::Hue;
                break;

            case Controls::ColorSpectrumComponents::SaturationValue:
                isSaturationValue = true;
                [[fallthrough]]; // fallthrough is explicitly wanted
            case Controls::ColorSpectrumComponents::SaturationHue:
                incrementChannel = Controls::ColorPickerHsvChannel::Saturation;
                break;

            case Controls::ColorSpectrumComponents::ValueHue:
            case Controls::ColorSpectrumComponents::ValueSaturation:
                incrementChannel = Controls::ColorPickerHsvChannel::Value;
                break;
            }
        }
        else if (args.Key() == Key::Up ||
            args.Key() == Key::Down)
        {
            switch (Components())
            {
            case Controls::ColorSpectrumComponents::SaturationHue:
            case Controls::ColorSpectrumComponents::ValueHue:
                incrementChannel = Controls::ColorPickerHsvChannel::Hue;
                break;

            case Controls::ColorSpectrumComponents::HueSaturation:
            case Controls::ColorSpectrumComponents::ValueSaturation:
                incrementChannel = Controls::ColorPickerHsvChannel::Saturation;
                break;

            case Controls::ColorSpectrumComponents::SaturationValue:
                isSaturationValue = true;
                [[fallthrough]]; // fallthrough is explicitly wanted
            case Controls::ColorSpectrumComponents::HueValue:
                incrementChannel = Controls::ColorPickerHsvChannel::Value;
                break;
            }
        }

        double minBound = 0;
        double maxBound = 0;

        switch (incrementChannel)
        {
        case Controls::ColorPickerHsvChannel::Hue:
            minBound = MinHue();
            maxBound = MaxHue();
            break;

        case Controls::ColorPickerHsvChannel::Saturation:
            minBound = MinSaturation();
            maxBound = MaxSaturation();
            break;

        case Controls::ColorPickerHsvChannel::Value:
            minBound = MinValue();
            maxBound = MaxValue();
            break;
        }

        // The order of saturation and value in the spectrum is reversed - the max value is at the bottom while the min value is at the top -
        // so we want left and up to be lower for hue, but higher for saturation and value.
        // This will ensure that the icon always moves in the direction of the key press.
        IncrementDirection direction =
            (incrementChannel == Controls::ColorPickerHsvChannel::Hue && (args.Key() == Key::Left || args.Key() == Key::Up)) ||
            (incrementChannel != Controls::ColorPickerHsvChannel::Hue && (args.Key() == Key::Right || args.Key() == Key::Down)) ?
            IncrementDirection::Lower :
            IncrementDirection::Higher;

        // Image is flipped in RightToLeft, so we need to invert direction in that case.
        // The combination saturation and value is also flipped, so we need to invert in that case too.
        // If both are false, we don't need to invert.
        // If both are true, we would invert twice, so not invert at all.
        if ((FlowDirection() == Xaml::FlowDirection::RightToLeft) != isSaturationValue &&
            (args.Key() == Key::Left || args.Key() == Key::Right))
        {
            if (direction == IncrementDirection::Higher)
            {
                direction = IncrementDirection::Lower;
            }
            else
            {
                direction = IncrementDirection::Higher;
            }
        }

        const IncrementAmount amount = isControlDown ? IncrementAmount::Large : IncrementAmount::Small;

        const winrt::Windows::Foundation::Numerics::float4 hsvColor = HsvColor();
        UpdateColor(IncrementColorChannel(Hsv(hsv::GetHue(hsvColor), hsv::GetSaturation(hsvColor), hsv::GetValue(hsvColor)), incrementChannel, direction, amount, true /* shouldWrap */, minBound, std::max(minBound, maxBound)));
        args.Handled(true);
    }

    void ColorSpectrum::update_state(bool useTransitions)
    {
        if (!applied) return;
        auto thisAsControl = self().as<Controls::Control>();

        if (!Template())
        {
            bool ring = Shape() == ColorSpectrumShape::Ring;
            if (auto part = rectangle.get()) part.Visibility(ring ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
            if (auto part = ellipse.get()) part.Visibility(ring ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (auto panel = selection.get())
            {
                double diameter = m_shouldShowLargeSelection ? 48. : 16.;
                panel.Width(diameter);
                panel.Height(diameter);
            }
            bool light = SelectionEllipseShouldBeLight();
            auto stroke = [](bool white)
            {
                return Media::SolidColorBrush(white ? Argb{ 255, 255, 255, 255 } : Argb{ 255, 0, 0, 0 });
            };
            if (auto part = GetTemplateChild(L"SelectionEllipse").try_as<Shapes::Ellipse>())
            {
                auto current = part.Stroke().try_as<Media::SolidColorBrush>();
                if (!current || bool(current.Color().R) != light) part.Stroke(stroke(light));
                part.Opacity(m_isPointerOver && !pointer ? .8 : 1.);
            }
            if (auto part = GetTemplateChild(L"FocusEllipse").try_as<Shapes::Ellipse>())
            {
                auto current = part.Stroke().try_as<Media::SolidColorBrush>();
                if (!current || bool(current.Color().R) == light) part.Stroke(stroke(!light));
                part.Margin({ -2, -2, -2, -2 });
                part.Visibility(IsEnabled() && FocusState() == Xaml::FocusState::Keyboard ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            }
            return;
        }

        if (pointer)
        {
            Xaml::VisualStateManager::GoToState(thisAsControl, m_shouldShowLargeSelection ? L"PressedLarge" : L"Pressed", useTransitions);
        }
        else if (m_isPointerOver)
        {
            Xaml::VisualStateManager::GoToState(thisAsControl, L"PointerOver", useTransitions);
        }
        else
        {
            Xaml::VisualStateManager::GoToState(thisAsControl, L"Normal", useTransitions);
        }

        Xaml::VisualStateManager::GoToState(thisAsControl, Shape() == Controls::ColorSpectrumShape::Box ? L"BoxSelected" : L"RingSelected", useTransitions);
        Xaml::VisualStateManager::GoToState(thisAsControl, SelectionEllipseShouldBeLight() ? L"SelectionEllipseLight" : L"SelectionEllipseDark", useTransitions);

        if (IsEnabled() && FocusState() != Xaml::FocusState::Unfocused)
        {
            if (FocusState() == Xaml::FocusState::Pointer)
            {
                Xaml::VisualStateManager::GoToState(thisAsControl, L"PointerFocused", useTransitions);
            }
            else
            {
                Xaml::VisualStateManager::GoToState(thisAsControl, L"Focused", useTransitions);
            }
        }
        else
        {
            Xaml::VisualStateManager::GoToState(thisAsControl, L"Unfocused", useTransitions);
        }
    }

    bool ColorSpectrum::SelectionEllipseShouldBeLight()
    {
        // The selection ellipse should be light if and only if the chosen color
        // contrasts more with black than it does with white.
        // To find how much something contrasts with white, we use the equation
        // for relative luminance, which is given by
        //
        // L = 0.2126 * Rg + 0.7152 * Gg + 0.0722 * Bg
        //
        // where Xg = { X/3294 if X <= 10, (R/269 + 0.0513)^2.4 otherwise }
        //
        // If L is closer to 1, then the color is closer to white; if it is closer to 0,
        // then the color is closer to black.  This is based on the fact that the human
        // eye perceives green to be much brighter than red, which in turn is perceived to be
        // brighter than blue.
        //
        // If the third dimension is value, then we won't be updating the spectrum's displayed colors,
        // so in that case we should use a value of 1 when considering the backdrop
        // for the selection ellipse.
        winrt::Windows::UI::Color displayedColor = {};

        if (Components() == Controls::ColorSpectrumComponents::HueSaturation ||
            Components() == Controls::ColorSpectrumComponents::SaturationHue)
        {
            const winrt::Windows::Foundation::Numerics::float4 hsvColor = HsvColor();
            const Rgb color = HsvToRgb(Hsv(hsv::GetHue(hsvColor), hsv::GetSaturation(hsvColor), 1.0));
            displayedColor = ColorFromRgba(color, hsv::GetAlpha(hsvColor));
        }
        else
        {
            displayedColor = Color();
        }

        const double rg = displayedColor.R <= 10 ? displayedColor.R / 3294.0 : pow(displayedColor.R / 269.0 + 0.0513, 2.4);
        const double gg = displayedColor.G <= 10 ? displayedColor.G / 3294.0 : pow(displayedColor.G / 269.0 + 0.0513, 2.4);
        const double bg = displayedColor.B <= 10 ? displayedColor.B / 3294.0 : pow(displayedColor.B / 269.0 + 0.0513, 2.4);

        return 0.2126 * rg + 0.7152 * gg + 0.0722 * bg <= 0.5;
    }

    ColorSpectrum::Argb ColorSpectrum::DefaultColor() { return { 255, 255, 255, 255 }; }

    ColorSpectrum::Hsva ColorSpectrum::DefaultHsvColor() { return { 0, 0, 1, 1 }; }

    int ColorSpectrum::DefaultMaxHue() { return 359; }

    int ColorSpectrum::DefaultMaxSaturation() { return 100; }

    int ColorSpectrum::DefaultMaxValue() { return 100; }

    ColorSpectrumComponents ColorSpectrum::DefaultComponents() { return ColorSpectrumComponents::HueSaturation; }
}
