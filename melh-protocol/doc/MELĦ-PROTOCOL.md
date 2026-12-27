# MELĦ-PROTOCOL

The Melħ protocol (Maltese: _salt_) is a reliable stream transport protocol built upon [RS-485](https://en.wikipedia.org/wiki/RS-485).
It is intended for transit via a RS-485 physical layer.  The immediate application is smart terminals for the household.

## General Overview

RS-485 provides a physical layer.

TODO: In lieu of Modbus, we need to provide CRC packet validation.

The initial usage scenario for Melħ is that the terminal (client) requests a connection to an application on the host (server).
From there, the host allocates a stream.
Then, the terminal can conduct an interactive session on that stream until it is closed.

- All strings UTF-8 or a subset.
- All integer values will be little endian

## Hosts

- As with RS-485 and Modbus, Melħ could be a multidrop protocol.
  The initial implementation focusses on a single-drop (host to terminal) usage.

- each node will have a persisted UUID which is used in some operations.

## Packet

Melħ packets start with

00: `12 48 1F CA 01 00 00 00    ss ss ss ss cc cc cc cc`

- this indicates verrsion 1.0.0.0 of the protocol
- during experimentation, the minor (last bits) may change, systems will reject on any mismatch
- ss is the size of the packet total (including header)
- cc is the checksum (may be CRC-16 to start)

10: `SS SS SS SS SS SS SS SS    SS SS SS SS SS SS SS SS`

20: `TT TT TT TT TT TT TT TT    TT TT TT TT TT TT TT TT`

- SS and TT are 128-bit (GUID) source and target addresses.
- initially, all bits will be 0 except for the last byte that will be hard coded (assigned):  00 for host, CC for client.

30: `00 tt 00 00 00 00 00 00    vv vv vv vv vv vv vv vv`

- tt is the packet type (see below) and vv is an optional operand
- 00s are padding, reserved for future use

40: `ss ss ss ss AA AA AA AA    rr rr rr rr mm mm mm mm`

- ss is the highest SENT sequence (0 means nothing sent)
  `send-max`
- AA is the highest ACKed sequence (0 means nothing acked)
  `send-ack`
- rr is the highest in-order RECEIVED sequence 
  `recv-max`
- mm is the highest out of order RECEIVED sequence
 (if equal to rr, then nothing was received out of order)
  `recv-ooo`

50: `SS SS 00 00 00 00 00 00    DD DD 00 00 00 00 00 00`

- source and dest port numbers

60:  _data_

- data starts here:  string payload for `o/O` or stream payload for `d`

## Packet types

- `d` stream data
- `i` idle
    - no message. just idle
- `p` ping
    - 'val' is a random value identifying the packet
    - receiver sends back a `P` pong with the same val
- `P` pong (ping-ack)
    - 'val' is returned with a copy of the val from `p`
- `a` ack
    - 'val' is the sequence number of the other side, marking the packet as received
    - TODO investigate using the header value to obviate the ack
- `n` nack
    - 'val' is the seq number of a packet that is expected or failed and should be retried
- `c` close
    - request close of port
- `C` close-ack
    - acknowlege close 
    - val is 0
    - on error: 'err' is code and 'str' is message
- `o` open
    - 'str' is service ID, such as `/app/salt`, see service ids
    - `/app/*` is a request for a list (discovery)
- `O` open-ack
    - acknowledge open
    - 'str' is copied
    - from/to ports setup
    - on error: ports are 0, and str is error msg


## Ports and Stream Addresses

- a port is a 16 bit value, with 0x0000 meaning unknown, 0x0001 used for control, and 0xFFFF reserved for wildcard use. 
  Thus the normal port numbers in practice will be 0x0002-0xFFFE inclusive. 
- a port number is a slot, specific to one side (one client or server)
- other than port 0, Melħ entities do not typically "listen" on a specific port number. (i.e. port 80 http).  rather, a port is only used as a dynamically allocated slot.
- a stream address consists of a port number on both sides, so for example (with C and S being client and server): `C1234-S5678` meaning port 1234 on the client, and port 5678 on the server.
- one could even say `C1234` == `S5678` because these port numbers won't be reused with any other combination until that stream is closed.
- The special stream, `C1-S1` is pre-opened and is used for control.

## Streams

- Streams are reliable. 
- Streams are ordered and chunky. Each side will only receive the next chunk when all prior chunks have already been sent.

### Stream Handshake

- Each packet contains a sequence number. 
- TODO: sequence number starts at 1
- Packets may be of any length, 1 byte up to the MTU (tbd)
- The sender keeps all outgoing packets in a ring buffer.
- When a packet is confirmed received by the other side, it's removed from the buffer.
- TODO: For now, we'll just have 'confirm' message and a 'resend' message.
- TODO: for now, we fail if we hit max seq! 
- The sequence number is global to the c/s pair.
- When a 'close' message is sent, the stream is closed by both sides.
- Stream 1 (control) is never closed.

### Stream pseudo-code

Note: 
- 1 global lock (TODO)
- their-recv: the lowest sequence number they have acked  that's still in the buffer
- our-send: the highest seq number we have sent from app

- their-send: the highest seq number they have claimed
- our-recv: the highest seq number we have sent to app

#### send from app

- data: payload

1. LOCK
2. our-sequence++
3. allocate buffer memory
4. send
5. add to per-peer send-ring 
6. UNLOCK

#### nack 

- data: sequence number

1. LOCK
2. validate- sequence is in ring
3. resend that packet
4. UNLOCK
5. log + statistics "nack received"

#### ack

- data: sequence number

1. LOCK
2. validate: sequence is in buffer
3. remove from buffer
4. walk through removed buffer items, update their-recv if sequence > their-recv
5. UNLOCK
6. log successful ack

#### recv

- data: `seq` number, payload

1. LOCK
2. validate else log and exit
    (malformed packet)
3. if seq < our-recv:
    drop and log
    (we already received and acked this packet, it was sent twice)
4. add to ring buffer in order
5. if seq == our-recv:
    while min <= oldmax: collect buf[min] to app, min++, clear buf
    (normal case! we received the expected next packet)
6. elif seq > our-recv: log/stat ooo packet
    (we recieved a packet that wasn't the next in line)
7. if seq > their-send:
    their-send = seq (new max from them)
    resend nack for all missing between our-recv, their-send
8. send ack(seq)

## Control messages

Control messages have a header area and a variable length string.

These messages are not sent in the stream, but are unreliable control messages.

### Control fields

- from
    - uuid
    - port
- to
    - uuid
    - port
- type (see below) - 1 byte char
- sequences
    - last "highest" sent sequence (mine)
    - last "highest" received sequence (yours)
- int32 val
- int32 err code - 0 on all-ok.  high bit: 1 for error (0x80000000) (rest is an error code). If high bit is 0, low bits are a bitfield of warnings.
- string str (operand, 0 terminated - or 00 byte)

## Apps

Some apps envisioned include:

- `/app/salt/serial` - serial data (e.g. VT100 terminal stream) access to Salt
- `/app/salt/rtty` - remote terminal (derived from libghostty refresh) access to Salt

## History

An earlier conception of this protocol used [modbus](https://modbus.org) as the underlying protocol, however it was not well suited to this application.

## License

[Apache-2.0](../LICENSE)