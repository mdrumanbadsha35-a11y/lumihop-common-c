#pragma once

#include "Limelight.h"

// Clipboard synchronization (protocol extension)
//
// Text is carried in either direction as a series of PTYPE_CLIPBOARD control messages. Each one
// starts with this little-endian header, followed by a piece of the UTF-8 text:
//
//   uint8_t  version      CLIPBOARD_VERSION
//   uint8_t  format       CLIPBOARD_FORMAT_UTF8 or CLIPBOARD_FORMAT_STATE
//   uint16_t reserved     0
//   uint32_t transferId   Same for all chunks of one text
//   uint32_t totalLength  Length of the whole text in bytes
//   uint32_t offset       Position of this chunk in the text
//
// Chunks are sent in order on a reliable channel. A chunk at offset 0 abandons any partial transfer.
//
// Neither side sends text until the client turns synchronization on. It does that, and turns it off again,
// with a CLIPBOARD_FORMAT_STATE message, whose data is a single byte: 1 for on, 0 for off.
#define PTYPE_CLIPBOARD 0x5580

#define CLIPBOARD_VERSION 1
#define CLIPBOARD_FORMAT_UTF8 1
#define CLIPBOARD_FORMAT_STATE 2
#define CLIPBOARD_HEADER_SIZE 16
#define CLIPBOARD_CHUNK_SIZE 8192

typedef struct _CLIPBOARD_ASSEMBLER {
    char* text;
    uint32_t transferId;
    uint32_t totalLength;
    uint32_t received;
} CLIPBOARD_ASSEMBLER, *PCLIPBOARD_ASSEMBLER;

void clipboardWriteHeader(uint8_t* header, uint8_t format, uint32_t transferId, uint32_t totalLength, uint32_t offset);

// Returns true when a text is complete. The caller must free() *text.
bool clipboardAssemblerAdd(PCLIPBOARD_ASSEMBLER assembler, const uint8_t* payload, uint32_t length,
                           char** text, uint32_t* textLength);
void clipboardAssemblerReset(PCLIPBOARD_ASSEMBLER assembler);
