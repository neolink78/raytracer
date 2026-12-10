#pragma once

#include <cstdint>
#include <string>

#include "net/connection.h"

// Part 03 of the RFC, rule 2 (ADR 0026): every message is a 4-byte unsigned length, big-endian,
// then that many bytes of JSON. A length of 0 or above 64 MiB is refused.

constexpr std::uint32_t maxMessageLength = 67108864; // 64 MiB

// The length of text in 4 bytes, then text. Throws std::runtime_error if text is empty or too long.
std::string encodeFrame(const std::string& text);

// Reads a length from 4 bytes. Throws std::runtime_error on 0, or a length above maxMessageLength.
std::uint32_t readLength(const std::string& bytes);

// Sends text as a frame.
void sendFrame(Connection& connection, const std::string& text);

// Waits for a whole frame, and gives its text. Throws on a wrong length, before reading the text.
std::string receiveFrame(Connection& connection);
