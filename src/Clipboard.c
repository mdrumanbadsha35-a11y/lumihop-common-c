#include "Clipboard.h"

#include <stdlib.h>
#include <string.h>

static void put32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void clipboardWriteHeader(uint8_t* header, uint8_t format, uint32_t transferId, uint32_t totalLength, uint32_t offset) {
    header[0] = CLIPBOARD_VERSION;
    header[1] = format;
    header[2] = 0;
    header[3] = 0;
    put32(header + 4, transferId);
    put32(header + 8, totalLength);
    put32(header + 12, offset);
}

void clipboardAssemblerReset(PCLIPBOARD_ASSEMBLER assembler) {
    free(assembler->text);
    memset(assembler, 0, sizeof(*assembler));
}

bool clipboardAssemblerAdd(PCLIPBOARD_ASSEMBLER assembler, const uint8_t* payload, uint32_t length,
                           char** text, uint32_t* textLength) {
    uint32_t transferId, totalLength, offset, dataLength;

    // Formats and versions we don't know are ignored without disturbing a transfer in progress
    if (length <= CLIPBOARD_HEADER_SIZE || payload[0] != CLIPBOARD_VERSION || payload[1] != CLIPBOARD_FORMAT_UTF8) {
        return false;
    }

    transferId = get32(payload + 4);
    totalLength = get32(payload + 8);
    offset = get32(payload + 12);
    dataLength = length - CLIPBOARD_HEADER_SIZE;

    if (offset == 0) {
        clipboardAssemblerReset(assembler);

        if (totalLength == 0 || totalLength > LI_CLIPBOARD_MAX_TEXT_LENGTH) {
            return false;
        }

        assembler->text = malloc((size_t)totalLength + 1);
        if (assembler->text == NULL) {
            return false;
        }
        assembler->transferId = transferId;
        assembler->totalLength = totalLength;
    }

    if (assembler->text == NULL) {
        return false;
    }

    if (transferId != assembler->transferId || totalLength != assembler->totalLength ||
            offset != assembler->received || dataLength > totalLength - offset) {
        clipboardAssemblerReset(assembler);
        return false;
    }

    memcpy(assembler->text + offset, payload + CLIPBOARD_HEADER_SIZE, dataLength);
    assembler->received += dataLength;
    if (assembler->received != totalLength) {
        return false;
    }

    assembler->text[totalLength] = 0;
    *text = assembler->text;
    *textLength = totalLength;
    assembler->text = NULL;
    clipboardAssemblerReset(assembler);
    return true;
}
