// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime::geometry
{
    xaml::Media::PathGeometry parse_path(std::wstring_view text);
    xaml::Media::PathFigureCollection parse_figures(std::wstring_view text);
    xaml::Media::PointCollection parse_points(std::wstring_view text);
    xaml::Media::DoubleCollection parse_doubles(std::wstring_view text);
}
