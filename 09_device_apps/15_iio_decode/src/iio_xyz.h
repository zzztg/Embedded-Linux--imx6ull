#ifndef IIO_XYZ_H
#define IIO_XYZ_H

enum { FRAME_BYTES = 6 };

static inline int decode_be16(const unsigned char *bytes)
{
    unsigned int word = ((unsigned int)bytes[0] << 8) | bytes[1];
    if (word & 0x8000u)
        return (int)word - 0x10000;
    return (int)word;
}

#endif
