#include "core/protocol.h"

#include <limits>
#include <stdexcept>

namespace qrsq {
namespace {
constexpr std::uint8_t CommandMagic = 0xAA;
constexpr std::uint8_t AckMagic = 0x55;
constexpr std::uint8_t Version = 1;

void appendU16(std::vector<std::uint8_t> &out, const std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>(value & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xFFU));
}

void appendU32(std::vector<std::uint8_t> &out, const std::uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8) {
        out.push_back(static_cast<std::uint8_t>((value >> shift) & 0xFFU));
    }
}

std::uint16_t readU16(const std::vector<std::uint8_t> &bytes, const std::size_t offset)
{
    return static_cast<std::uint16_t>(bytes[offset])
        | (static_cast<std::uint16_t>(bytes[offset + 1]) << 8U);
}

std::uint32_t readU32(const std::vector<std::uint8_t> &bytes, const std::size_t offset)
{
    std::uint32_t value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8) {
        value |= static_cast<std::uint32_t>(bytes[offset + shift / 8U]) << shift;
    }
    return value;
}
} // namespace

std::uint16_t crc16Ccitt(const std::uint8_t *data, const std::size_t size)
{
    std::uint16_t crc = 0xFFFFU;
    for (std::size_t index = 0; index < size; ++index) {
        crc ^= static_cast<std::uint16_t>(data[index]) << 8U;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000U) != 0U
                ? static_cast<std::uint16_t>((crc << 1U) ^ 0x1021U)
                : static_cast<std::uint16_t>(crc << 1U);
        }
    }
    return crc;
}

std::vector<std::uint8_t> encodeCommandFrame(
    const std::uint32_t commandId,
    const std::vector<std::uint8_t> &payload)
{
    if (payload.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw std::invalid_argument("payload is too large");
    }

    std::vector<std::uint8_t> frame;
    frame.reserve(10U + payload.size());
    frame.push_back(CommandMagic);
    frame.push_back(Version);
    appendU32(frame, commandId);
    appendU16(frame, static_cast<std::uint16_t>(payload.size()));
    frame.insert(frame.end(), payload.begin(), payload.end());
    appendU16(frame, crc16Ccitt(frame.data(), frame.size()));
    return frame;
}

std::vector<std::uint8_t> encodeAckFrame(const std::uint32_t commandId, const std::uint8_t status)
{
    std::vector<std::uint8_t> frame;
    frame.reserve(9);
    frame.push_back(AckMagic);
    frame.push_back(Version);
    appendU32(frame, commandId);
    frame.push_back(status);
    appendU16(frame, crc16Ccitt(frame.data(), frame.size()));
    return frame;
}

std::optional<AckFrame> decodeAckFrame(const std::vector<std::uint8_t> &bytes)
{
    if (bytes.size() != 9 || bytes[0] != AckMagic || bytes[1] != Version) {
        return std::nullopt;
    }
    const auto expected = readU16(bytes, 7);
    const auto actual = crc16Ccitt(bytes.data(), 7);
    if (expected != actual) {
        return std::nullopt;
    }
    return AckFrame{readU32(bytes, 2), bytes[6]};
}

std::optional<std::uint32_t> decodeCommandId(const std::vector<std::uint8_t> &bytes)
{
    if (bytes.size() < 10 || bytes[0] != CommandMagic || bytes[1] != Version) {
        return std::nullopt;
    }
    const std::uint16_t length = readU16(bytes, 6);
    if (bytes.size() != static_cast<std::size_t>(10U + length)) {
        return std::nullopt;
    }
    const auto expected = readU16(bytes, bytes.size() - 2U);
    const auto actual = crc16Ccitt(bytes.data(), bytes.size() - 2U);
    if (expected != actual) {
        return std::nullopt;
    }
    return readU32(bytes, 2);
}

} // namespace qrsq
