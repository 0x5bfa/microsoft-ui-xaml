// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PersonPicture/PersonPicture.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    PersonPicture::Visual PersonPicture::default_content()
    {
        UpdateDefaultBrushes();
        Controls::Grid grid;
        grid.Name(L"RootGrid");
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        auto center = [](Element const& part)
        {
            part.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
            part.VerticalAlignment(Xaml::VerticalAlignment::Center);
            Automation::AutomationProperties::SetAccessibilityView(part, Automation::Peers::AccessibilityView::Raw);
        };
        Controls::TextBlock initials;
        initials.Name(L"InitialsTextBlock");
        center(initials);
        template_binding(initials, Controls::TextBlock::ForegroundProperty(), ForegroundProperty());
        template_binding(initials, Controls::TextBlock::FontWeightProperty(), FontWeightProperty());
        grid.Children().Append(initials);
        Shapes::Ellipse photo;
        photo.Name(L"PersonPictureEllipse");
        photo.FlowDirection(Xaml::FlowDirection::LeftToRight);
        grid.Children().Append(photo);

        auto badgeBrush = [](Element const& part, Identifier const& property, hstring const& key, winrt::Windows::UI::Color color)
        {
            get_self<Xaml::implementation::FrameworkElement>(part)->initialize(
                mux::runtime::descriptor(property), Media::SolidColorBrush(color));
            part.SetThemeResourceBinding(property, key);
        };
        Controls::Grid badge;
        badge.Name(L"BadgeGrid");
        badge.VerticalAlignment(Xaml::VerticalAlignment::Top);
        badge.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        badge.Margin({ 0, -4, -4, 0 });
        Shapes::Ellipse border;
        border.Name(L"BadgingBackgroundEllipse");
        badgeBrush(border, Shapes::Shape::FillProperty(), L"PersonPictureEllipseBadgeFillThemeBrush", { 255, 0, 103, 192 });
        border.SetThemeResourceBinding(Shapes::Shape::StrokeProperty(), L"PersonPictureEllipseBadgeStrokeThemeBrush");
        border.StrokeThickness(2);
        badge.Children().Append(border);
        Shapes::Ellipse circle;
        circle.Name(L"BadgingEllipse");
        badge.Children().Append(circle);
        Controls::TextBlock number;
        number.Name(L"BadgeNumberTextBlock");
        center(number);
        badgeBrush(number, Controls::TextBlock::ForegroundProperty(), L"PersonPictureEllipseBadgeForegroundThemeBrush",
            { 255, 255, 255, 255 });
        badge.Children().Append(number);
        Controls::FontIcon glyph;
        glyph.Name(L"BadgeGlyphIcon");
        center(glyph);
        badgeBrush(glyph, Controls::IconElement::ForegroundProperty(), L"PersonPictureEllipseBadgeForegroundThemeBrush",
            { 255, 255, 255, 255 });
        badge.Children().Append(glyph);
        grid.Children().Append(badge);
        return grid;
    }

    void PersonPicture::paint(Surface& surface, Rect const& rect, double opacity)
    {
        if (Template()) return;
        auto radius = std::min(rect.Width, rect.Height) * .5f;
        surface.box(rect, Background(), BorderBrush(), BorderThickness(), opacity,
            { radius, radius, radius, radius }, BackgroundSizing());

        // Match UniformToFill and crop the image to the circular plate even on
        // drawing surfaces without a native ImageBrush backend.
        auto drawPhoto = [&](Media::ImageSource const& source, Rect area)
        {
            if (!source || area.Width <= 0 || area.Height <= 0) return;
            auto bitmap = get_self<Media::implementation::ImageSource>(source)->frame();
            if (!bitmap.pixels || !bitmap.width || !bitmap.height) return;
            Surface::Fill fill{ area };
            fill.draw = [bitmap, area, opacity](ID2D1RenderTarget* target, ID2D1Brush*)
            {
                auto stride = bitmap.width * 4;
                if (bitmap.pixels.Length() < stride * bitmap.height) throw hresult_invalid_argument();
                com_ptr<ID2D1Bitmap> image;
                auto properties = D2D1::BitmapProperties(D2D1::PixelFormat(
                    DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
                check_hresult(target->CreateBitmap(D2D1::SizeU(bitmap.width, bitmap.height),
                    bitmap.pixels.data(), stride, properties, image.put()));
                com_ptr<ID2D1BitmapBrush> brush;
                check_hresult(target->CreateBitmapBrush(image.get(), brush.put()));
                auto scale = std::max(area.Width / bitmap.width, area.Height / bitmap.height);
                auto center = D2D1::Point2F(area.X + area.Width * .5f, area.Y + area.Height * .5f);
                brush->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale) * D2D1::Matrix3x2F::Translation(
                    center.x - bitmap.width * scale * .5f, center.y - bitmap.height * scale * .5f));
                brush->SetOpacity(float(opacity));
                target->FillEllipse(D2D1::Ellipse(center, area.Width * .5f, area.Height * .5f), brush.get());
            };
            surface.submit(std::move(fill));
        };
        if (!IsGroup()) drawPhoto(CurrentImage(), rect);
        drawPhoto(BadgeImageSource(), { rect.Width - radius + 4, -4, radius, radius });
    }
}
