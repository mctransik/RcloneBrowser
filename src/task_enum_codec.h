#pragma once

#include <QDataStream>
#include <stdexcept>
#include <type_traits>

namespace TaskEnumCodec {

// Qt_5_2 stores the legacy task enums as 32-bit integers. Decode into a
// separate integer instead of aliasing an enum reference as quint32&.
// Rejected values must not reach the task UI or the rclone command builder.
template <typename Enum>
QDataStream &read(QDataStream &stream, Enum &value, Enum maximum) {
  static_assert(std::is_enum_v<Enum>, "Expected a task enum");
  static_assert(sizeof(Enum) == sizeof(quint32),
                "Legacy task enums must be 32-bit");
  quint32 raw = 0;
  stream >> raw;
  if (stream.status() != QDataStream::Ok)
    return stream; // Caller checks incomplete/truncated input.
  if (raw > static_cast<quint32>(maximum))
    throw std::runtime_error("invalid saved task enum");
  value = static_cast<Enum>(raw);
  return stream;
}

} // namespace TaskEnumCodec
