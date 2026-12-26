#include "trysac/micro_bench/text.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace microbench {

namespace {

constexpr std::string_view kHexDigits = "0123456789abcdef";
constexpr unsigned kFirstPrintable = 0x20U;
constexpr unsigned kAsciiLimit = 0x80U;
constexpr unsigned kContinuationMask = 0xC0U;
constexpr unsigned kContinuationTag = 0x80U;
constexpr unsigned kContinuationBits = 0x3FU;
constexpr std::uint32_t kMaxCodePoint = 0x10FFFFU;
constexpr std::uint32_t kSurrogateFirst = 0xD800U;
constexpr std::uint32_t kSurrogateLast = 0xDFFFU;

/// Strict UTF-8 check: no overlong forms, no surrogates, nothing above U+10FFFF.
bool is_valid_utf8(std::string_view text) {
  std::size_t i = 0;
  while (i < text.size()) {
    const auto lead = static_cast<unsigned>(static_cast<unsigned char>(text.at(i)));
    if (lead < kAsciiLimit) {
      ++i;
      continue;
    }
    std::size_t length = 0;
    std::uint32_t code_point = 0;
    std::uint32_t minimum = 0;
    if (lead >= 0xC2U && lead <= 0xDFU) {
      length = 2;
      code_point = lead & 0x1FU;
      minimum = 0x80U;
    } else if ((lead & 0xF0U) == 0xE0U) {
      length = 3;
      code_point = lead & 0x0FU;
      minimum = 0x800U;
    } else if (lead >= 0xF0U && lead <= 0xF4U) {
      length = 4;
      code_point = lead & 0x07U;
      minimum = 0x10000U;
    } else {
      return false;
    }
    if (i + length > text.size()) {
      return false;
    }
    for (std::size_t k = 1; k < length; ++k) {
      const auto next = static_cast<unsigned>(static_cast<unsigned char>(text.at(i + k)));
      if ((next & kContinuationMask) != kContinuationTag) {
        return false;
      }
      code_point = (code_point << 6U) | (next & kContinuationBits);
    }
    if (code_point < minimum || code_point > kMaxCodePoint ||
        (code_point >= kSurrogateFirst && code_point <= kSurrogateLast)) {
      return false;
    }
    i += length;
  }
  return true;
}

void append_escaped(std::string& out, std::string_view text) {
  for (const char c : text) {
    switch (c) {
      case '"':
        out += R"(\")";
        break;
      case '\\':
        out += R"(\\)";
        break;
      case '\n':
        out += R"(\n)";
        break;
      case '\r':
        out += R"(\r)";
        break;
      case '\t':
        out += R"(\t)";
        break;
      case '\b':
        out += R"(\b)";
        break;
      case '\f':
        out += R"(\f)";
        break;
      default: {
        const auto byte = static_cast<unsigned>(static_cast<unsigned char>(c));
        if (byte < kFirstPrintable) {
          out += R"(\u00)";
          out += kHexDigits.at(byte >> 4U);
          out += kHexDigits.at(byte & 0x0FU);
        } else {
          out += c;
        }
      }
    }
  }
}

void append_number(std::string& out, double value) {
  if (!std::isfinite(value)) {
    throw Error("invalid_result", "result values must be finite");
  }
  std::array<char, 32> buffer{};
  const auto converted = std::to_chars(buffer.data(), std::to_address(buffer.end()), value);
  out.append(buffer.data(), converted.ptr);
}

}  // namespace

std::string to_json(const Result& result) {
  validate_name(result.name);
  if (!is_valid_utf8(result.name)) {
    throw Error("invalid_name", "benchmark name is not valid UTF-8");
  }
  std::string out;
  out += R"({"name":")";
  append_escaped(out, result.name);
  out += R"(","median_ns":)";
  append_number(out, result.median_ns);
  out += R"(,"mad_ns":)";
  append_number(out, result.mad_ns);
  out += R"(,"ci_low_ns":)";
  append_number(out, result.ci_low_ns);
  out += R"(,"ci_high_ns":)";
  append_number(out, result.ci_high_ns);
  out += R"(,"samples":)";
  out += std::to_string(result.samples);
  out += R"(,"iterations":)";
  out += std::to_string(result.iterations);
  out += '}';
  return out;
}

std::string_view verdict_name(Verdict verdict) {
  switch (verdict) {
    case Verdict::faster:
      return "faster";
    case Verdict::slower:
      return "slower";
    case Verdict::inconclusive:
      return "inconclusive";
  }
  throw Error("invalid_result", "unknown verdict");
}

}  // namespace microbench
