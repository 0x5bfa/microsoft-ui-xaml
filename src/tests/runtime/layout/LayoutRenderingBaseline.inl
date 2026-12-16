// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    struct LayoutBaselineLayer
    {
        Rect bounds;
        Rect clip;
        std::array<double, 4> rgba;
        ui::Thickness border{};
        double cornerRadius{};
        bool hollow{};
        bool glyphMask{};
        bool glyphsObserved{};
    };

    void verify_layout_rendering(Surface const& frame, std::string_view folder, std::string_view baseline)
    {
        using namespace winrt::Windows::Data::Xml::Dom;
        std::string path = "fixtures/";
        path += folder;
        path += "/";
        path += baseline;
        path += ".master.xml";
        std::ifstream stream(path, std::ios::binary);
        CHECK(stream);
        std::string xml{ std::istreambuf_iterator<char>(stream), {} };
        XmlDocument master;
        master.LoadXml(to_hstring(xml));

        auto number = [](XmlElement const& element, wchar_t const* key, double fallback = 0.0)
        {
            auto text = element.GetAttribute(key);
            if (text.empty()) return fallback;
            wchar_t* end{};
            double value = std::wcstod(text.c_str(), &end);
            CHECK(end == text.c_str() + text.size());
            return value;
        };

        std::vector<LayoutBaselineLayer> layers;
        for (auto const& node : master.SelectNodes(L"//wucSpriteVisual"))
        {
            auto sprite = node.as<XmlElement>();
            LayoutBaselineLayer layer{};
            layer.bounds = { float(number(sprite, L"OffsetX")), float(number(sprite, L"OffsetY")),
                float(number(sprite, L"SizeX")), float(number(sprite, L"SizeY")) };
            CHECK(layer.bounds.Width > 0 && layer.bounds.Height > 0);
            layer.clip = layer.bounds;
            if (auto nodeClip = sprite.SelectSingleNode(L"Clip"))
            {
                auto clip = nodeClip.as<XmlElement>();
                float left = float(number(clip, L"ClipLeft"));
                float top = float(number(clip, L"ClipTop"));
                layer.clip = { layer.bounds.X + left, layer.bounds.Y + top,
                    layer.bounds.Width - left - float(number(clip, L"ClipRight")),
                    layer.bounds.Height - top - float(number(clip, L"ClipBottom")) };
            }

            auto colorNode = sprite.SelectSingleNode(L"ColorBrush");
            if (auto nodeMask = sprite.SelectSingleNode(L"MaskBrush"))
            {
                colorNode = nodeMask.SelectSingleNode(L"Source/ColorBrush");
                if (auto nodeGrid = nodeMask.SelectSingleNode(L"Mask/NineGridBrush"))
                {
                    auto clip = sprite.SelectSingleNode(L"../../Clip").as<XmlElement>();
                    layer.cornerRadius = number(clip, L"ClipTopLeftRadiusX");
                    for (auto key : { L"ClipTopLeftRadiusY", L"ClipTopRightRadiusX", L"ClipTopRightRadiusY",
                        L"ClipBottomLeftRadiusX", L"ClipBottomLeftRadiusY", L"ClipBottomRightRadiusX", L"ClipBottomRightRadiusY" })
                        CHECK(number(clip, key) == layer.cornerRadius);
                    auto grid = nodeGrid.as<XmlElement>();
                    layer.hollow = grid.GetAttribute(L"isCenterHollow") == L"True";
                    layer.border = { number(grid, L"LeftInset"), number(grid, L"TopInset"),
                        number(grid, L"RightInset"), number(grid, L"BottomInset") };
                }
                else
                {
                    // The archived glyph mask references a surface without storing its pixels.
                    CHECK(nodeMask.SelectSingleNode(L"Mask/SurfaceBrush"));
                    CHECK(colorNode.as<XmlElement>().GetAttribute(L"Color") == L"#ffffffff");
                    layer.glyphMask = true;
                    layers.push_back(layer);
                    continue;
                }
            }
            auto color = colorNode.as<XmlElement>().GetAttribute(L"Color");
            auto& [red, green, blue, alpha] = layer.rgba;
            alpha = 1.0;
            if (color.starts_with(L"rgb "))
                CHECK(swscanf_s(color.c_str(), L"rgb {%lf, %lf, %lf}", &red, &green, &blue) == 3);
            else
                CHECK(swscanf_s(color.c_str(), L"Argb {%lf, %lf, %lf, %lf}", &alpha, &red, &green, &blue) == 4);
            alpha *= number(sprite, L"Opacity", 1.0);
            layers.push_back(layer);
        }
        CHECK(!layers.empty());
        CHECK(layers.front().bounds.Width == frame.width && layers.front().bounds.Height == frame.height);
        CHECK(frame.pixels.size() == size_t(frame.width) * frame.height);

        auto contains = [](Rect rect, double x, double y)
        {
            return x >= rect.X && y >= rect.Y && x < rect.X + rect.Width && y < rect.Y + rect.Height;
        };
        // Legacy SpriteVisual, rectangular clip and nine-grid mask cover these fixtures.
        // Compare premultiplied pixels away from the rounded antialiasing boundary.
        for (int row = 0; row < frame.height; ++row)
        {
            for (int column = 0; column < frame.width; ++column)
            {
                double x = column + 0.5;
                double y = row + 0.5;
                std::array<double, 4> expected{};
                bool antialiased = false;
                for (auto const& layer : layers)
                {
                    if (layer.glyphMask || !contains(layer.clip, x, y)) continue;
                    auto [left, top, width, height] = layer.bounds;
                    auto radius = layer.cornerRadius;
                    if (radius)
                    {
                        auto dx = x - std::clamp(x, left + radius, left + width - radius);
                        auto dy = y - std::clamp(y, top + radius, top + height - radius);
                        auto distance = std::hypot(dx, dy);
                        if (std::abs(distance - radius) < 1.0)
                        {
                            antialiased = true;
                            break;
                        }
                        if (distance > radius) continue;
                    }
                    if (layer.hollow && contains({
                        left + float(layer.border.Left), top + float(layer.border.Top),
                        width - float(layer.border.Left + layer.border.Right),
                        height - float(layer.border.Top + layer.border.Bottom) }, x, y))
                        continue;

                    auto alpha = layer.rgba[3];
                    for (size_t index = 0; index < 3; ++index)
                        expected[index] = layer.rgba[index] * alpha + expected[index] * (1 - alpha);
                    expected[3] = alpha + expected[3] * (1 - alpha);
                }
                if (antialiased) continue;

                uint32_t actual = frame.pixels[size_t(row) * frame.width + column];
                for (unsigned index = 0; index < expected.size(); ++index)
                {
                    constexpr unsigned shifts[]{ 16, 8, 0, 24 };
                    int channel = int((actual >> shifts[index]) & 0xff);
                    int target = int(std::lround(expected[index] * 255));
                    if (std::abs(channel - target) <= 2) continue;
                    bool inGlyphMask = false;
                    for (auto& layer : layers)
                    {
                        if (!layer.glyphMask || !contains(layer.clip, x, y) || !contains(layer.bounds, x, y))
                            continue;
                        layer.glyphsObserved = true;
                        inGlyphMask = true;
                    }
                    if (!inGlyphMask)
                    {
                        std::fprintf(stderr, "%s pixel (%d, %d), channel %u: expected %d, got %d\n",
                            path.c_str(), column, row, index, target, channel);
                        CHECK(false);
                    }
                    break;
                }
            }
        }
        for (auto const& layer : layers)
        {
            if (layer.glyphMask) CHECK(layer.glyphsObserved);
        }
    }
