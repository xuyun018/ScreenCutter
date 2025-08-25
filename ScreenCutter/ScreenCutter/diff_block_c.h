#ifndef DIFF_BLOCK_C_H
#define DIFF_BLOCK_C_H
//---------------------------------------------------------------------------
#include <stdint.h>
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
uint8_t diffFullBlock_32_C(const uint8_t *image1, const uint8_t *image2);
uint8_t diffFullBlock_16_C(const uint8_t *image1, const uint8_t *image2);
uint8_t diffFullBlock_8_C(const uint8_t *image1, const uint8_t *image2);
//---------------------------------------------------------------------------
#endif
