// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/PathGeometry/PathGeometry.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/PathGeometry/PathMarkup.h"

#include <charconv>

namespace mux::runtime::geometry
{
    namespace
    {
        namespace media = xaml::Media;
        using Point = winrt::Windows::Foundation::Point;

        [[noreturn]] void invalid()
        {
            throw winrt::hresult_invalid_argument(L"Invalid geometry markup");
        }

        // XAML numbers are invariant, including on systems using a decimal
        // comma. Read one number at a time so signs can delimit coordinates.
        struct Reader
        {
            explicit Reader(std::wstring_view text)
            {
                input.reserve(text.size());
                for (auto c : text)
                {
                    if (c > 127) invalid();
                    input.push_back(char(c));
                }
                rest = input;
            }

            char peek()
            {
                while (!rest.empty() && std::string_view(" \t\r\n\f\v").find(rest.front()) != std::string_view::npos)
                    rest.remove_prefix(1);
                return rest.empty() ? 0 : rest.front();
            }

            bool done() { peek(); return rest.empty(); }

            bool take(char token)
            {
                if (peek() != token) return false;
                rest.remove_prefix(1);
                return true;
            }

            char command(char previous)
            {
                char c = peek();
                if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z'))
                {
                    rest.remove_prefix(1);
                    return c;
                }
                if (!previous) invalid();
                take(',');
                return previous;
            }

            bool flag(bool separator = true)
            {
                if (separator) take(',');
                if (take('1')) return true;
                if (take('0')) return false;
                invalid();
            }

            template<class T = float>
            T number(bool separator = true, bool allowSign = true)
            {
                if (separator) take(',');
                char c = peek();
                if (!allowSign && (c == '+' || c == '-')) invalid();
                if (c == '+')
                {
                    rest.remove_prefix(1);
                    if (rest.empty() || rest.front() == '-') invalid();
                }
                T value{};
                auto first = rest.data();
                auto [last, error] = std::from_chars(first, first + rest.size(), value);
                if (error != std::errc{} || !std::isfinite(value)) invalid();
                rest.remove_prefix(size_t(last - first));
                return value;
            }

        private:
            std::string input;
            std::string_view rest;
        };

        struct PathReader : Reader
        {
            using Reader::Reader;

            media::PathGeometry read(bool allowFill)
            {
                media::PathGeometry result;
                if (allowFill && (take('F') || take('f')))
                    result.FillRule(flag(false) ? media::FillRule::Nonzero : media::FillRule::EvenOdd);

                char repeat{};
                while (!done())
                {
                    auto token = command(repeat);
                    relative = token >= 'a' && token <= 'z';
                    auto op = relative ? char(token - 'a' + 'A') : token;
                    repeat = token;
                    if (op == 'M')
                    {
                        start(point(false));
                        repeat = relative ? 'l' : 'L';
                    }
                    else if (op == 'Z')
                    {
                        if (figure)
                        {
                            current = figure.StartPoint();
                            figure.IsClosed(true);
                            finish();
                        }
                        repeat = 0;
                    }
                    else
                    {
                        if (!figure)
                        {
                            if (figures.empty()) invalid();
                            start(current);
                        }
                        segment(op);
                    }
                    previous = op;
                }
                finish();
                if (!figures.empty()) result.Figures().ReplaceAll(figures);
                return result;
            }

        private:
            void start(Point value)
            {
                finish();
                figure = media::PathFigure();
                current = value;
                figure.StartPoint(current);
            }

            void finish()
            {
                if (!figure) return;
                // Publish once per figure to avoid repeatedly copying tracked
                // references while reading long paths from a resource.
                if (!segments.empty()) figure.Segments().ReplaceAll(segments);
                segments.clear();
                figures.push_back(figure);
                figure = nullptr;
            }

            static Point checked(Point value)
            {
                if (!std::isfinite(value.X) || !std::isfinite(value.Y)) invalid();
                return value;
            }

            Point point(bool separator = true)
            {
                Point p{ number(separator), number() };
                if (relative) p = { p.X + current.X, p.Y + current.Y };
                return checked(p);
            }

            Point reflected(char first, char smooth) const
            {
                if (previous != first && previous != smooth) return current;
                return checked({ 2 * current.X - control.X, 2 * current.Y - control.Y });
            }

            void segment(char op)
            {
                switch (op)
                {
                case 'H':
                case 'V':
                case 'L':
                {
                    if (op == 'L') current = point(false);
                    else
                    {
                        auto& value = op == 'H' ? current.X : current.Y;
                        value = (relative ? value : 0.f) + number(false);
                    }
                    media::LineSegment line;
                    line.Point(checked(current));
                    segments.push_back(line);
                    break;
                }
                case 'C':
                case 'S':
                {
                    media::BezierSegment cubic;
                    cubic.Point1(op == 'C' ? point(false) : reflected('C', 'S'));
                    control = point(op == 'C');
                    cubic.Point2(control);
                    current = point();
                    cubic.Point3(current);
                    segments.push_back(cubic);
                    break;
                }
                case 'Q':
                case 'T':
                {
                    media::QuadraticBezierSegment quadratic;
                    control = op == 'Q' ? point(false) : reflected('Q', 'T');
                    quadratic.Point1(control);
                    current = point(op == 'Q');
                    quadratic.Point2(current);
                    segments.push_back(quadratic);
                    break;
                }
                case 'A':
                {
                    media::ArcSegment arc;
                    arc.Size({ number(false, false), number(true, false) });
                    arc.RotationAngle(number());
                    arc.IsLargeArc(flag());
                    arc.SweepDirection(flag() ? media::SweepDirection::Clockwise : media::SweepDirection::Counterclockwise);
                    current = point();
                    arc.Point(current);
                    segments.push_back(arc);
                    break;
                }
                default:
                    invalid();
                }
            }

            Point current{}, control{};
            bool relative{};
            char previous{};
            media::PathFigure figure{ nullptr };
            std::vector<media::PathSegment> segments;
            std::vector<media::PathFigure> figures;
        };
    }

    xaml::Media::PathGeometry parse_path(std::wstring_view text)
    {
        return PathReader(text).read(true);
    }

    xaml::Media::PathFigureCollection parse_figures(std::wstring_view text)
    {
        return PathReader(text).read(false).Figures();
    }

    xaml::Media::PointCollection parse_points(std::wstring_view text)
    {
        Reader reader(text);
        xaml::Media::PointCollection result;
        while (!reader.done()) result.Append({ reader.number(result.Size() != 0), reader.number() });
        return result;
    }

    xaml::Media::DoubleCollection parse_doubles(std::wstring_view text)
    {
        Reader reader(text);
        xaml::Media::DoubleCollection result;
        while (!reader.done()) result.Append(reader.number<double>(result.Size() != 0));
        return result;
    }
}
