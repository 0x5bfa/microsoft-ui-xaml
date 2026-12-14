// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Globalization.NumberFormatting.h>
#include <regex>
#include <stack>

namespace mux::runtime::numbers
{
    using Parser = winrt::Windows::Globalization::NumberFormatting::INumberParser;
    using Result = winrt::Windows::Foundation::IReference<double>;

    enum class MathTokenType
    {
        Numeric,
        Operator,
        Parenthesis,
    };

    struct MathToken
    {
        MathToken(MathTokenType t, wchar_t c) : Type(t), Char(c), Value(std::numeric_limits<double>::quiet_NaN()) {}
        MathToken(MathTokenType t, double d) : Type(t), Char(0), Value(d) {}

        MathTokenType Type;
        wchar_t Char;
        double Value;
    };

    class Expression
    {
        public:
            static Result Compute(const std::wstring_view expr, const Parser& numberParser);

        private:
            static std::vector<MathToken> GetTokens(std::wstring_view input, const Parser& numberParser);

            static std::tuple<double, size_t> GetNextNumber(std::wstring_view input, const Parser& numberParser,
                const std::wregex& numberPattern);
            static int constexpr GetPrecedenceValue(wchar_t c);

            static std::vector<MathToken> ConvertInfixToPostfix(const std::vector<MathToken>& tokens);

            static Result ComputePostfixExpression(const std::vector<MathToken>& tokens);
    };
}
