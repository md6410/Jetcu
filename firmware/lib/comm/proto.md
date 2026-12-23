# Format of a protocol description

What the web station stores as an own protocol. `jl_user_protocol_load()` reads it, `jl_protocol_store()` writes it. All
numbers least significant byte first, floats IEEE single. The meaning of each value is explained in `jl_proto.h`.

| Part | Content |
|---|---|
| Head, 40 bytes | `4A 50 50 31` ("JPP1"), CAN u8 (1) or serial (0), stop bits u8, number of messages u16, of fields u16, of pairs u16, bits per second u32, name 24 bytes ending with 0 |
| Per message, 14 bytes | identifier u32, period ms u16, first field u16, number of fields u16, flags u8, length u8, check kind u8, first checked byte u8 |
| Per field, 16 bytes | signal u16, byte u8, shift u8, bits u8, place u8, flags u8, map u8, scale f32, offset f32 |
| Per pair, 9 bytes | map u8, value f32, value on the wire f32 |

At most 24 messages, 96 fields and 48 pairs. A description with contradictions is refused with a text that says why.
