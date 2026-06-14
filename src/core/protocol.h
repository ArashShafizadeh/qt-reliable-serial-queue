#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace qrsq {

struct AckFrame {
    std::uint32_t commandId = 0;
    std::uint8_t status = 0;
};

std::uint16_t crc16Ccitt(const std::uint8_t *data, std::size_t size);
std::vector<std::uint8_t> encodeCommandFrame(
    std::uint32_t commandId,
    const std::vector<std::uint8_t> &payload);
std::vector<std::uint8_t> encodeAckFrame(std::uint32_t commandId, std::uint8_t status = 0);
std::optional<AckFrame> decodeAckFrame(const std::vector<std::uint8_t> &bytes);
std::optional<std::uint32_t> decodeCommandId(const std::vector<std::uint8_t> &bytes);

} // namespace qrsq
