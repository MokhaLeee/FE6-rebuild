#include "prelude.h"
#include "msg.h"

extern u32 const gMsgHuffmanTable[];
extern u32 const *const gMsgHuffmanTableRoot;

IWRAM_FUNC
void DecodeString(char const *src, char *dst)
{
	u32 const *node_base = gMsgHuffmanTable;
	u32 const *root = gMsgHuffmanTableRoot;
	int bits_left = 0;
	unsigned byte = 0;

	for (;;) {
		u32 const *node = root;

		for (;;) {
			u32 value;
			unsigned index;

			if (--bits_left < 0) {
				byte = (u8)*src++;
				bits_left = 7;
			}

			index = (byte & 1) ? (*node >> 16) : (*node & 0xFFFF);
			byte >>= 1;
			node = node_base + index;
			value = *node;

			if ((i32)value >= 0)
				continue;

			if (value & 0xFF00) {
				*dst++ = value;
				*dst++ = value >> 8;
				break;
			}

			*dst = value;
			if ((value & 0xFF) == 0)
				return;

			dst++;
			break;
		}
	}
}
