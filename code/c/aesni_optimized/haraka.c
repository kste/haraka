#include "haraka.h"
#include <stdio.h>

u128 rc[40];

#if defined(__VAES__) && defined(__AVX512F__) && defined(__AVX512VL__)
static __m512i rc512[40];

#define AES2_ZMM(s0, s1, rci) \
  s0 = _mm512_aesenc_epi128(s0, rc512[rci]); \
  s1 = _mm512_aesenc_epi128(s1, rc512[(rci) + 1]); \
  s0 = _mm512_aesenc_epi128(s0, rc512[(rci) + 2]); \
  s1 = _mm512_aesenc_epi128(s1, rc512[(rci) + 3]);

#define AES2_ZMM_2x(a0, a1, b0, b1, rci) \
  a0 = _mm512_aesenc_epi128(a0, rc512[rci]); \
  a1 = _mm512_aesenc_epi128(a1, rc512[(rci) + 1]); \
  b0 = _mm512_aesenc_epi128(b0, rc512[rci]); \
  b1 = _mm512_aesenc_epi128(b1, rc512[(rci) + 1]); \
  a0 = _mm512_aesenc_epi128(a0, rc512[(rci) + 2]); \
  a1 = _mm512_aesenc_epi128(a1, rc512[(rci) + 3]); \
  b0 = _mm512_aesenc_epi128(b0, rc512[(rci) + 2]); \
  b1 = _mm512_aesenc_epi128(b1, rc512[(rci) + 3]);

#define MIX2_ZMM(s0, s1) \
  tmp = _mm512_unpacklo_epi32(s0, s1); \
  s1  = _mm512_unpackhi_epi32(s0, s1); \
  s0  = tmp;

#define AES4_ZMM(s0, s1, s2, s3, rci) \
  s0 = _mm512_aesenc_epi128(s0, rc512[rci]); \
  s1 = _mm512_aesenc_epi128(s1, rc512[(rci) + 1]); \
  s2 = _mm512_aesenc_epi128(s2, rc512[(rci) + 2]); \
  s3 = _mm512_aesenc_epi128(s3, rc512[(rci) + 3]); \
  s0 = _mm512_aesenc_epi128(s0, rc512[(rci) + 4]); \
  s1 = _mm512_aesenc_epi128(s1, rc512[(rci) + 5]); \
  s2 = _mm512_aesenc_epi128(s2, rc512[(rci) + 6]); \
  s3 = _mm512_aesenc_epi128(s3, rc512[(rci) + 7]);

#define AES4_ZMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, rci) \
  a0 = _mm512_aesenc_epi128(a0, rc512[rci]); \
  a1 = _mm512_aesenc_epi128(a1, rc512[(rci) + 1]); \
  a2 = _mm512_aesenc_epi128(a2, rc512[(rci) + 2]); \
  a3 = _mm512_aesenc_epi128(a3, rc512[(rci) + 3]); \
  b0 = _mm512_aesenc_epi128(b0, rc512[rci]); \
  b1 = _mm512_aesenc_epi128(b1, rc512[(rci) + 1]); \
  b2 = _mm512_aesenc_epi128(b2, rc512[(rci) + 2]); \
  b3 = _mm512_aesenc_epi128(b3, rc512[(rci) + 3]); \
  a0 = _mm512_aesenc_epi128(a0, rc512[(rci) + 4]); \
  a1 = _mm512_aesenc_epi128(a1, rc512[(rci) + 5]); \
  a2 = _mm512_aesenc_epi128(a2, rc512[(rci) + 6]); \
  a3 = _mm512_aesenc_epi128(a3, rc512[(rci) + 7]); \
  b0 = _mm512_aesenc_epi128(b0, rc512[(rci) + 4]); \
  b1 = _mm512_aesenc_epi128(b1, rc512[(rci) + 5]); \
  b2 = _mm512_aesenc_epi128(b2, rc512[(rci) + 6]); \
  b3 = _mm512_aesenc_epi128(b3, rc512[(rci) + 7]);

#define MIX4_ZMM(s0, s1, s2, s3) \
  tmp = _mm512_unpacklo_epi32(s0, s1); \
  s0  = _mm512_unpackhi_epi32(s0, s1); \
  s1  = _mm512_unpacklo_epi32(s2, s3); \
  s2  = _mm512_unpackhi_epi32(s2, s3); \
  s3  = _mm512_unpacklo_epi32(s0, s2); \
  s0  = _mm512_unpackhi_epi32(s0, s2); \
  s2  = _mm512_unpackhi_epi32(s1, tmp); \
  s1  = _mm512_unpacklo_epi32(s1, tmp);

#define LOAD_HARAKA512_4x_ZMM(in_ptr, s0, s1, s2, s3) \
  do { \
    __m512i v0 = _mm512_loadu_si512((const void *)(in_ptr)); \
    __m512i v1 = _mm512_loadu_si512((const void *)((in_ptr) + 64)); \
    __m512i v2 = _mm512_loadu_si512((const void *)((in_ptr) + 128)); \
    __m512i v3 = _mm512_loadu_si512((const void *)((in_ptr) + 192)); \
    __m512i t0 = _mm512_shuffle_i64x2(v0, v1, _MM_SHUFFLE(1, 0, 1, 0)); \
    __m512i t1 = _mm512_shuffle_i64x2(v0, v1, _MM_SHUFFLE(3, 2, 3, 2)); \
    __m512i t2 = _mm512_shuffle_i64x2(v2, v3, _MM_SHUFFLE(1, 0, 1, 0)); \
    __m512i t3 = _mm512_shuffle_i64x2(v2, v3, _MM_SHUFFLE(3, 2, 3, 2)); \
    (s0) = _mm512_shuffle_i64x2(t0, t2, _MM_SHUFFLE(2, 0, 2, 0)); \
    (s1) = _mm512_shuffle_i64x2(t0, t2, _MM_SHUFFLE(3, 1, 3, 1)); \
    (s2) = _mm512_shuffle_i64x2(t1, t3, _MM_SHUFFLE(2, 0, 2, 0)); \
    (s3) = _mm512_shuffle_i64x2(t1, t3, _MM_SHUFFLE(3, 1, 3, 1)); \
  } while (0)

#define STORE_HARAKA512_4x_ZMM(out_ptr, s0, s1, s2, s3) \
  do { \
    __m512i lo = _mm512_unpackhi_epi64((s0), (s1)); \
    __m512i hi = _mm512_unpacklo_epi64((s2), (s3)); \
    __m512i u0 = _mm512_shuffle_i64x2(lo, hi, _MM_SHUFFLE(1, 0, 1, 0)); \
    __m512i u1 = _mm512_shuffle_i64x2(lo, hi, _MM_SHUFFLE(3, 2, 3, 2)); \
    _mm512_storeu_si512((void *)(out_ptr), _mm512_shuffle_i64x2(u0, u0, _MM_SHUFFLE(3, 1, 2, 0))); \
    _mm512_storeu_si512((void *)((out_ptr) + 64), _mm512_shuffle_i64x2(u1, u1, _MM_SHUFFLE(3, 1, 2, 0))); \
  } while (0)
#elif defined(__VAES__) && defined(__AVX2__)
static __m256i rc256[40];

#define AES2_YMM_2x(a0, a1, b0, b1, rci) \
  a0 = _mm256_aesenc_epi128(a0, rc256[rci]); \
  a1 = _mm256_aesenc_epi128(a1, rc256[(rci) + 1]); \
  b0 = _mm256_aesenc_epi128(b0, rc256[rci]); \
  b1 = _mm256_aesenc_epi128(b1, rc256[(rci) + 1]); \
  a0 = _mm256_aesenc_epi128(a0, rc256[(rci) + 2]); \
  a1 = _mm256_aesenc_epi128(a1, rc256[(rci) + 3]); \
  b0 = _mm256_aesenc_epi128(b0, rc256[(rci) + 2]); \
  b1 = _mm256_aesenc_epi128(b1, rc256[(rci) + 3]);

#define MIX2_YMM(s0, s1) \
  tmp = _mm256_unpacklo_epi32(s0, s1); \
  s1  = _mm256_unpackhi_epi32(s0, s1); \
  s0  = tmp;

#define AES4_YMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, rci) \
  a0 = _mm256_aesenc_epi128(a0, rc256[rci]); \
  a1 = _mm256_aesenc_epi128(a1, rc256[(rci) + 1]); \
  a2 = _mm256_aesenc_epi128(a2, rc256[(rci) + 2]); \
  a3 = _mm256_aesenc_epi128(a3, rc256[(rci) + 3]); \
  b0 = _mm256_aesenc_epi128(b0, rc256[rci]); \
  b1 = _mm256_aesenc_epi128(b1, rc256[(rci) + 1]); \
  b2 = _mm256_aesenc_epi128(b2, rc256[(rci) + 2]); \
  b3 = _mm256_aesenc_epi128(b3, rc256[(rci) + 3]); \
  a0 = _mm256_aesenc_epi128(a0, rc256[(rci) + 4]); \
  a1 = _mm256_aesenc_epi128(a1, rc256[(rci) + 5]); \
  a2 = _mm256_aesenc_epi128(a2, rc256[(rci) + 6]); \
  a3 = _mm256_aesenc_epi128(a3, rc256[(rci) + 7]); \
  b0 = _mm256_aesenc_epi128(b0, rc256[(rci) + 4]); \
  b1 = _mm256_aesenc_epi128(b1, rc256[(rci) + 5]); \
  b2 = _mm256_aesenc_epi128(b2, rc256[(rci) + 6]); \
  b3 = _mm256_aesenc_epi128(b3, rc256[(rci) + 7]);

#define MIX4_YMM(s0, s1, s2, s3) \
  tmp = _mm256_unpacklo_epi32(s0, s1); \
  s0  = _mm256_unpackhi_epi32(s0, s1); \
  s1  = _mm256_unpacklo_epi32(s2, s3); \
  s2  = _mm256_unpackhi_epi32(s2, s3); \
  s3  = _mm256_unpacklo_epi32(s0, s2); \
  s0  = _mm256_unpackhi_epi32(s0, s2); \
  s2  = _mm256_unpackhi_epi32(s1, tmp); \
  s1  = _mm256_unpacklo_epi32(s1, tmp);
#endif

void load_constants() {
  rc[0] = _mm_set_epi32(0x0684704c,0xe620c00a,0xb2c5fef0,0x75817b9d);
  rc[1] = _mm_set_epi32(0x8b66b4e1,0x88f3a06b,0x640f6ba4,0x2f08f717);
  rc[2] = _mm_set_epi32(0x3402de2d,0x53f28498,0xcf029d60,0x9f029114);
  rc[3] = _mm_set_epi32(0x0ed6eae6,0x2e7b4f08,0xbbf3bcaf,0xfd5b4f79);
  rc[4] = _mm_set_epi32(0xcbcfb0cb,0x4872448b,0x79eecd1c,0xbe397044);
  rc[5] = _mm_set_epi32(0x7eeacdee,0x6e9032b7,0x8d5335ed,0x2b8a057b);
  rc[6] = _mm_set_epi32(0x67c28f43,0x5e2e7cd0,0xe2412761,0xda4fef1b);
  rc[7] = _mm_set_epi32(0x2924d9b0,0xafcacc07,0x675ffde2,0x1fc70b3b);
  rc[8] = _mm_set_epi32(0xab4d63f1,0xe6867fe9,0xecdb8fca,0xb9d465ee);
  rc[9] = _mm_set_epi32(0x1c30bf84,0xd4b7cd64,0x5b2a404f,0xad037e33);
  rc[10] = _mm_set_epi32(0xb2cc0bb9,0x941723bf,0x69028b2e,0x8df69800);
  rc[11] = _mm_set_epi32(0xfa0478a6,0xde6f5572,0x4aaa9ec8,0x5c9d2d8a);
  rc[12] = _mm_set_epi32(0xdfb49f2b,0x6b772a12,0x0efa4f2e,0x29129fd4);
  rc[13] = _mm_set_epi32(0x1ea10344,0xf449a236,0x32d611ae,0xbb6a12ee);
  rc[14] = _mm_set_epi32(0xaf044988,0x4b050084,0x5f9600c9,0x9ca8eca6);
  rc[15] = _mm_set_epi32(0x21025ed8,0x9d199c4f,0x78a2c7e3,0x27e593ec);
  rc[16] = _mm_set_epi32(0xbf3aaaf8,0xa759c9b7,0xb9282ecd,0x82d40173);
  rc[17] = _mm_set_epi32(0x6260700d,0x6186b017,0x37f2efd9,0x10307d6b);
  rc[18] = _mm_set_epi32(0x5aca45c2,0x21300443,0x81c29153,0xf6fc9ac6);
  rc[19] = _mm_set_epi32(0x9223973c,0x226b68bb,0x2caf92e8,0x36d1943a);
  rc[20] = _mm_set_epi32(0xd3bf9238,0x225886eb,0x6cbab958,0xe51071b4);
  rc[21] = _mm_set_epi32(0xdb863ce5,0xaef0c677,0x933dfddd,0x24e1128d);
  rc[22] = _mm_set_epi32(0xbb606268,0xffeba09c,0x83e48de3,0xcb2212b1);
  rc[23] = _mm_set_epi32(0x734bd3dc,0xe2e4d19c,0x2db91a4e,0xc72bf77d);
  rc[24] = _mm_set_epi32(0x43bb47c3,0x61301b43,0x4b1415c4,0x2cb3924e);
  rc[25] = _mm_set_epi32(0xdba775a8,0xe707eff6,0x03b231dd,0x16eb6899);
  rc[26] = _mm_set_epi32(0x6df3614b,0x3c755977,0x8e5e2302,0x7eca472c);
  rc[27] = _mm_set_epi32(0xcda75a17,0xd6de7d77,0x6d1be5b9,0xb88617f9);
  rc[28] = _mm_set_epi32(0xec6b43f0,0x6ba8e9aa,0x9d6c069d,0xa946ee5d);
  rc[29] = _mm_set_epi32(0xcb1e6950,0xf957332b,0xa2531159,0x3bf327c1);
  rc[30] = _mm_set_epi32(0x2cee0c75,0x00da619c,0xe4ed0353,0x600ed0d9);
  rc[31] = _mm_set_epi32(0xf0b1a5a1,0x96e90cab,0x80bbbabc,0x63a4a350);
  rc[32] = _mm_set_epi32(0xae3db102,0x5e962988,0xab0dde30,0x938dca39);
  rc[33] = _mm_set_epi32(0x17bb8f38,0xd554a40b,0x8814f3a8,0x2e75b442);
  rc[34] = _mm_set_epi32(0x34bb8a5b,0x5f427fd7,0xaeb6b779,0x360a16f6);
  rc[35] = _mm_set_epi32(0x26f65241,0xcbe55438,0x43ce5918,0xffbaafde);
  rc[36] = _mm_set_epi32(0x4ce99a54,0xb9f3026a,0xa2ca9cf7,0x839ec978);
  rc[37] = _mm_set_epi32(0xae51a51a,0x1bdff7be,0x40c06e28,0x22901235);
  rc[38] = _mm_set_epi32(0xa0c1613c,0xba7ed22b,0xc173bc0f,0x48a659cf);
  rc[39] = _mm_set_epi32(0x756acc03,0x02288288,0x4ad6bdfd,0xe9c59da1);

#if defined(__VAES__) && defined(__AVX512F__) && defined(__AVX512VL__)
  for (int i = 0; i < 40; i++) {
    rc512[i] = _mm512_broadcast_i32x4(rc[i]);
  }
#elif defined(__VAES__) && defined(__AVX2__)
  for (int i = 0; i < 40; i++) {
    rc256[i] = _mm256_broadcastsi128_si256(rc[i]);
  }
#endif
}

void test_implementations() {
  unsigned char *in = (unsigned char *)calloc(64*8, sizeof(unsigned char));
  unsigned char *out256 = (unsigned char *)calloc(32*8, sizeof(unsigned char));
  unsigned char *out512 = (unsigned char *)calloc(32*8, sizeof(unsigned char));
  unsigned char testvector256[32] = {0x80, 0x27, 0xcc, 0xb8, 0x79, 0x49, 0x77, 0x4b,
                                     0x78, 0xd0, 0x54, 0x5f, 0xb7, 0x2b, 0xf7, 0x0c,
                                     0x69, 0x5c, 0x2a, 0x09, 0x23, 0xcb, 0xd4, 0x7b,
                                     0xba, 0x11, 0x59, 0xef, 0xbf, 0x2b, 0x2c, 0x1c};

  unsigned char testvector512[32] = {0xbe, 0x7f, 0x72, 0x3b, 0x4e, 0x80, 0xa9, 0x98,
                                     0x13, 0xb2, 0x92, 0x28, 0x7f, 0x30, 0x6f, 0x62,
                                     0x5a, 0x6d, 0x57, 0x33, 0x1c, 0xae, 0x5f, 0x34,
                                     0xdd, 0x92, 0x77, 0xb0, 0x94, 0x5b, 0xe2, 0xaa};

  int i;

  // Input for testvector
  for(i = 0; i < 512; i++) {
    in[i] = i % 64;
  }

  load_constants();
  haraka512_8x(out512, in);

  // Verify output
  for(i = 0; i < 32; i++) {
    if (out512[i % 32] != testvector512[i]) {
      printf("Error: testvector incorrect.\n");
      free(in);
      free(out256);
      free(out512);
      return;
    }
  }

  // Input for Haraka-256 testvector
  for (i = 0; i < 256; i++) {
    in[i] = i % 32;
  }
  haraka256_8x(out256, in);
  for (i = 0; i < 32; i++) {
    if (out256[i] != testvector256[i]) {
      printf("Error: testvector256 incorrect.\n");
      break;
    }
  }

  free(in);
  free(out256);
  free(out512);
}

void haraka256(unsigned char *out, const unsigned char *in) {
  __m128i s[2], tmp;

  s[0] = LOAD(in);
  s[1] = LOAD(in + 16);

  AES2(s[0], s[1], 0);
  MIX2(s[0], s[1]);

  AES2(s[0], s[1], 4);
  MIX2(s[0], s[1]);

  AES2(s[0], s[1], 8);
  MIX2(s[0], s[1]);

  AES2(s[0], s[1], 12);
  MIX2(s[0], s[1]);

  AES2(s[0], s[1], 16);
  MIX2(s[0], s[1]);

  s[0] = _mm_xor_si128(s[0], LOAD(in));
  s[1] = _mm_xor_si128(s[1], LOAD(in + 16));

  STORE(out, s[0]);
  STORE(out + 16, s[1]);
}

void haraka256_4x(unsigned char *out, const unsigned char *in) {
#if defined(__VAES__) && defined(__AVX512F__) && defined(__AVX512VL__)
  __m512i v0 = _mm512_loadu_si512((const void *)in);
  __m512i v1 = _mm512_loadu_si512((const void *)(in + 64));
  __m512i in0 = _mm512_shuffle_i64x2(v0, v1, _MM_SHUFFLE(2, 0, 2, 0));
  __m512i in1 = _mm512_shuffle_i64x2(v0, v1, _MM_SHUFFLE(3, 1, 3, 1));
  __m512i s0 = in0, s1 = in1, tmp;

  AES2_ZMM(s0, s1, 0);
  MIX2_ZMM(s0, s1);

  AES2_ZMM(s0, s1, 4);
  MIX2_ZMM(s0, s1);

  AES2_ZMM(s0, s1, 8);
  MIX2_ZMM(s0, s1);

  AES2_ZMM(s0, s1, 12);
  MIX2_ZMM(s0, s1);

  AES2_ZMM(s0, s1, 16);
  MIX2_ZMM(s0, s1);

  s0 = _mm512_xor_si512(s0, in0);
  s1 = _mm512_xor_si512(s1, in1);

  __m512i u0 = _mm512_shuffle_i64x2(s0, s1, _MM_SHUFFLE(1, 0, 1, 0));
  __m512i u1 = _mm512_shuffle_i64x2(s0, s1, _MM_SHUFFLE(3, 2, 3, 2));
  _mm512_storeu_si512((void *)out, _mm512_shuffle_i64x2(u0, u0, _MM_SHUFFLE(3, 1, 2, 0)));
  _mm512_storeu_si512((void *)(out + 64), _mm512_shuffle_i64x2(u1, u1, _MM_SHUFFLE(3, 1, 2, 0)));
#elif defined(__VAES__) && defined(__AVX2__)
  __m256i v0 = _mm256_loadu_si256((const __m256i *)in);
  __m256i v1 = _mm256_loadu_si256((const __m256i *)(in + 32));
  __m256i v2 = _mm256_loadu_si256((const __m256i *)(in + 64));
  __m256i v3 = _mm256_loadu_si256((const __m256i *)(in + 96));
  __m256i ina0 = _mm256_permute2x128_si256(v0, v1, 0x20);
  __m256i ina1 = _mm256_permute2x128_si256(v0, v1, 0x31);
  __m256i inb0 = _mm256_permute2x128_si256(v2, v3, 0x20);
  __m256i inb1 = _mm256_permute2x128_si256(v2, v3, 0x31);
  __m256i a0 = ina0, a1 = ina1, b0 = inb0, b1 = inb1, tmp;

  AES2_YMM_2x(a0, a1, b0, b1, 0);
  MIX2_YMM(a0, a1);
  MIX2_YMM(b0, b1);

  AES2_YMM_2x(a0, a1, b0, b1, 4);
  MIX2_YMM(a0, a1);
  MIX2_YMM(b0, b1);

  AES2_YMM_2x(a0, a1, b0, b1, 8);
  MIX2_YMM(a0, a1);
  MIX2_YMM(b0, b1);

  AES2_YMM_2x(a0, a1, b0, b1, 12);
  MIX2_YMM(a0, a1);
  MIX2_YMM(b0, b1);

  AES2_YMM_2x(a0, a1, b0, b1, 16);
  MIX2_YMM(a0, a1);
  MIX2_YMM(b0, b1);

  a0 = _mm256_xor_si256(a0, ina0);
  a1 = _mm256_xor_si256(a1, ina1);
  b0 = _mm256_xor_si256(b0, inb0);
  b1 = _mm256_xor_si256(b1, inb1);

  _mm256_storeu_si256((__m256i *)out,        _mm256_permute2x128_si256(a0, a1, 0x20));
  _mm256_storeu_si256((__m256i *)(out + 32), _mm256_permute2x128_si256(a0, a1, 0x31));
  _mm256_storeu_si256((__m256i *)(out + 64), _mm256_permute2x128_si256(b0, b1, 0x20));
  _mm256_storeu_si256((__m256i *)(out + 96), _mm256_permute2x128_si256(b0, b1, 0x31));
#else
  __m128i s[4][2], tmp;

  s[0][0] = LOAD(in);
  s[0][1] = LOAD(in + 16);
  s[1][0] = LOAD(in + 32);
  s[1][1] = LOAD(in + 48);
  s[2][0] = LOAD(in + 64);
  s[2][1] = LOAD(in + 80);
  s[3][0] = LOAD(in + 96);
  s[3][1] = LOAD(in + 112);

  // Round 1
  AES2_4x(s[0], s[1], s[2], s[3], 0);

  MIX2(s[0][0], s[0][1]);
  MIX2(s[1][0], s[1][1]);
  MIX2(s[2][0], s[2][1]);
  MIX2(s[3][0], s[3][1]);

  // Round 2
  AES2_4x(s[0], s[1], s[2], s[3], 4);

  MIX2(s[0][0], s[0][1]);
  MIX2(s[1][0], s[1][1]);
  MIX2(s[2][0], s[2][1]);
  MIX2(s[3][0], s[3][1]);

  // Round 3
  AES2_4x(s[0], s[1], s[2], s[3], 8);

  MIX2(s[0][0], s[0][1]);
  MIX2(s[1][0], s[1][1]);
  MIX2(s[2][0], s[2][1]);
  MIX2(s[3][0], s[3][1]);

  // Round 4
  AES2_4x(s[0], s[1], s[2], s[3], 12);

  MIX2(s[0][0], s[0][1]);
  MIX2(s[1][0], s[1][1]);
  MIX2(s[2][0], s[2][1]);
  MIX2(s[3][0], s[3][1]);

  // Round 5
  AES2_4x(s[0], s[1], s[2], s[3], 16);

  MIX2(s[0][0], s[0][1]);
  MIX2(s[1][0], s[1][1]);
  MIX2(s[2][0], s[2][1]);
  MIX2(s[3][0], s[3][1]);

  // Feed Forward
  s[0][0] = _mm_xor_si128(s[0][0], LOAD(in));
  s[0][1] = _mm_xor_si128(s[0][1], LOAD(in + 16));
  s[1][0] = _mm_xor_si128(s[1][0], LOAD(in + 32));
  s[1][1] = _mm_xor_si128(s[1][1], LOAD(in + 48));
  s[2][0] = _mm_xor_si128(s[2][0], LOAD(in + 64));
  s[2][1] = _mm_xor_si128(s[2][1], LOAD(in + 80));
  s[3][0] = _mm_xor_si128(s[3][0], LOAD(in + 96));
  s[3][1] = _mm_xor_si128(s[3][1], LOAD(in + 112));

  STORE(out, s[0][0]);
  STORE(out + 16, s[0][1]);
  STORE(out + 32, s[1][0]);
  STORE(out + 48, s[1][1]);
  STORE(out + 64, s[2][0]);
  STORE(out + 80, s[2][1]);
  STORE(out + 96, s[3][0]);
  STORE(out + 112, s[3][1]);
#endif
}

void haraka256_8x(unsigned char *out, const unsigned char *in) {
#if defined(__VAES__) && defined(__AVX512F__) && defined(__AVX512VL__)
  __m512i v0 = _mm512_loadu_si512((const void *)in);
  __m512i v1 = _mm512_loadu_si512((const void *)(in + 64));
  __m512i v2 = _mm512_loadu_si512((const void *)(in + 128));
  __m512i v3 = _mm512_loadu_si512((const void *)(in + 192));
  __m512i ina0 = _mm512_shuffle_i64x2(v0, v1, _MM_SHUFFLE(2, 0, 2, 0));
  __m512i ina1 = _mm512_shuffle_i64x2(v0, v1, _MM_SHUFFLE(3, 1, 3, 1));
  __m512i inb0 = _mm512_shuffle_i64x2(v2, v3, _MM_SHUFFLE(2, 0, 2, 0));
  __m512i inb1 = _mm512_shuffle_i64x2(v2, v3, _MM_SHUFFLE(3, 1, 3, 1));
  __m512i a0 = ina0, a1 = ina1, b0 = inb0, b1 = inb1, tmp;

  AES2_ZMM_2x(a0, a1, b0, b1, 0);
  MIX2_ZMM(a0, a1);
  MIX2_ZMM(b0, b1);

  AES2_ZMM_2x(a0, a1, b0, b1, 4);
  MIX2_ZMM(a0, a1);
  MIX2_ZMM(b0, b1);

  AES2_ZMM_2x(a0, a1, b0, b1, 8);
  MIX2_ZMM(a0, a1);
  MIX2_ZMM(b0, b1);

  AES2_ZMM_2x(a0, a1, b0, b1, 12);
  MIX2_ZMM(a0, a1);
  MIX2_ZMM(b0, b1);

  AES2_ZMM_2x(a0, a1, b0, b1, 16);
  MIX2_ZMM(a0, a1);
  MIX2_ZMM(b0, b1);

  a0 = _mm512_xor_si512(a0, ina0);
  a1 = _mm512_xor_si512(a1, ina1);
  b0 = _mm512_xor_si512(b0, inb0);
  b1 = _mm512_xor_si512(b1, inb1);

  __m512i u0 = _mm512_shuffle_i64x2(a0, a1, _MM_SHUFFLE(1, 0, 1, 0));
  __m512i u1 = _mm512_shuffle_i64x2(a0, a1, _MM_SHUFFLE(3, 2, 3, 2));
  __m512i u2 = _mm512_shuffle_i64x2(b0, b1, _MM_SHUFFLE(1, 0, 1, 0));
  __m512i u3 = _mm512_shuffle_i64x2(b0, b1, _MM_SHUFFLE(3, 2, 3, 2));
  _mm512_storeu_si512((void *)out,         _mm512_shuffle_i64x2(u0, u0, _MM_SHUFFLE(3, 1, 2, 0)));
  _mm512_storeu_si512((void *)(out + 64),  _mm512_shuffle_i64x2(u1, u1, _MM_SHUFFLE(3, 1, 2, 0)));
  _mm512_storeu_si512((void *)(out + 128), _mm512_shuffle_i64x2(u2, u2, _MM_SHUFFLE(3, 1, 2, 0)));
  _mm512_storeu_si512((void *)(out + 192), _mm512_shuffle_i64x2(u3, u3, _MM_SHUFFLE(3, 1, 2, 0)));
#else
  haraka256_4x(out, in);
  haraka256_4x(out + 128, in + 128);
#endif
}

void haraka512(unsigned char *out, const unsigned char *in) {
  u128 s[4], tmp;

  s[0] = LOAD(in);
  s[1] = LOAD(in + 16);
  s[2] = LOAD(in + 32);
  s[3] = LOAD(in + 48);

  AES4(s[0], s[1], s[2], s[3], 0);
  MIX4(s[0], s[1], s[2], s[3]);

  AES4(s[0], s[1], s[2], s[3], 8);
  MIX4(s[0], s[1], s[2], s[3]);

  AES4(s[0], s[1], s[2], s[3], 16);
  MIX4(s[0], s[1], s[2], s[3]);

  AES4(s[0], s[1], s[2], s[3], 24);
  MIX4(s[0], s[1], s[2], s[3]);

  AES4(s[0], s[1], s[2], s[3], 32);
  MIX4(s[0], s[1], s[2], s[3]);

  s[0] = _mm_xor_si128(s[0], LOAD(in));
  s[1] = _mm_xor_si128(s[1], LOAD(in + 16));
  s[2] = _mm_xor_si128(s[2], LOAD(in + 32));
  s[3] = _mm_xor_si128(s[3], LOAD(in + 48));

  TRUNCSTORE(out, s[0], s[1], s[2], s[3]);
}

void haraka512_4x(unsigned char *out, const unsigned char *in) {
#if defined(__VAES__) && defined(__AVX512F__) && defined(__AVX512VL__)
  __m512i in0, in1, in2, in3;
  LOAD_HARAKA512_4x_ZMM(in, in0, in1, in2, in3);
  __m512i s0 = in0, s1 = in1, s2 = in2, s3 = in3, tmp;

  AES4_ZMM(s0, s1, s2, s3, 0);
  MIX4_ZMM(s0, s1, s2, s3);

  AES4_ZMM(s0, s1, s2, s3, 8);
  MIX4_ZMM(s0, s1, s2, s3);

  AES4_ZMM(s0, s1, s2, s3, 16);
  MIX4_ZMM(s0, s1, s2, s3);

  AES4_ZMM(s0, s1, s2, s3, 24);
  MIX4_ZMM(s0, s1, s2, s3);

  AES4_ZMM(s0, s1, s2, s3, 32);
  MIX4_ZMM(s0, s1, s2, s3);

  s0 = _mm512_xor_si512(s0, in0);
  s1 = _mm512_xor_si512(s1, in1);
  s2 = _mm512_xor_si512(s2, in2);
  s3 = _mm512_xor_si512(s3, in3);

  STORE_HARAKA512_4x_ZMM(out, s0, s1, s2, s3);
#elif defined(__VAES__) && defined(__AVX2__)
  __m256i v0 = _mm256_loadu_si256((const __m256i *)in);
  __m256i v1 = _mm256_loadu_si256((const __m256i *)(in + 32));
  __m256i v2 = _mm256_loadu_si256((const __m256i *)(in + 64));
  __m256i v3 = _mm256_loadu_si256((const __m256i *)(in + 96));
  __m256i v4 = _mm256_loadu_si256((const __m256i *)(in + 128));
  __m256i v5 = _mm256_loadu_si256((const __m256i *)(in + 160));
  __m256i v6 = _mm256_loadu_si256((const __m256i *)(in + 192));
  __m256i v7 = _mm256_loadu_si256((const __m256i *)(in + 224));

  __m256i ina0 = _mm256_permute2x128_si256(v0, v2, 0x20);
  __m256i ina1 = _mm256_permute2x128_si256(v0, v2, 0x31);
  __m256i ina2 = _mm256_permute2x128_si256(v1, v3, 0x20);
  __m256i ina3 = _mm256_permute2x128_si256(v1, v3, 0x31);
  __m256i inb0 = _mm256_permute2x128_si256(v4, v6, 0x20);
  __m256i inb1 = _mm256_permute2x128_si256(v4, v6, 0x31);
  __m256i inb2 = _mm256_permute2x128_si256(v5, v7, 0x20);
  __m256i inb3 = _mm256_permute2x128_si256(v5, v7, 0x31);

  __m256i a0 = ina0, a1 = ina1, a2 = ina2, a3 = ina3;
  __m256i b0 = inb0, b1 = inb1, b2 = inb2, b3 = inb3, tmp;

  AES4_YMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 0);
  MIX4_YMM(a0, a1, a2, a3);
  MIX4_YMM(b0, b1, b2, b3);

  AES4_YMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 8);
  MIX4_YMM(a0, a1, a2, a3);
  MIX4_YMM(b0, b1, b2, b3);

  AES4_YMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 16);
  MIX4_YMM(a0, a1, a2, a3);
  MIX4_YMM(b0, b1, b2, b3);

  AES4_YMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 24);
  MIX4_YMM(a0, a1, a2, a3);
  MIX4_YMM(b0, b1, b2, b3);

  AES4_YMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 32);
  MIX4_YMM(a0, a1, a2, a3);
  MIX4_YMM(b0, b1, b2, b3);

  a0 = _mm256_xor_si256(a0, ina0);
  a1 = _mm256_xor_si256(a1, ina1);
  a2 = _mm256_xor_si256(a2, ina2);
  a3 = _mm256_xor_si256(a3, ina3);
  b0 = _mm256_xor_si256(b0, inb0);
  b1 = _mm256_xor_si256(b1, inb1);
  b2 = _mm256_xor_si256(b2, inb2);
  b3 = _mm256_xor_si256(b3, inb3);

  __m256i loa = _mm256_unpackhi_epi64(a0, a1);
  __m256i hia = _mm256_unpacklo_epi64(a2, a3);
  __m256i lob = _mm256_unpackhi_epi64(b0, b1);
  __m256i hib = _mm256_unpacklo_epi64(b2, b3);

  _mm256_storeu_si256((__m256i *)out,        _mm256_permute2x128_si256(loa, hia, 0x20));
  _mm256_storeu_si256((__m256i *)(out + 32), _mm256_permute2x128_si256(loa, hia, 0x31));
  _mm256_storeu_si256((__m256i *)(out + 64), _mm256_permute2x128_si256(lob, hib, 0x20));
  _mm256_storeu_si256((__m256i *)(out + 96), _mm256_permute2x128_si256(lob, hib, 0x31));
#else
  u128 s[4][4], tmp;

  s[0][0] = LOAD(in);
  s[0][1] = LOAD(in + 16);
  s[0][2] = LOAD(in + 32);
  s[0][3] = LOAD(in + 48);
  s[1][0] = LOAD(in + 64);
  s[1][1] = LOAD(in + 80);
  s[1][2] = LOAD(in + 96);
  s[1][3] = LOAD(in + 112);
  s[2][0] = LOAD(in + 128);
  s[2][1] = LOAD(in + 144);
  s[2][2] = LOAD(in + 160);
  s[2][3] = LOAD(in + 176);
  s[3][0] = LOAD(in + 192);
  s[3][1] = LOAD(in + 208);
  s[3][2] = LOAD(in + 224);
  s[3][3] = LOAD(in + 240);

  AES4_4x(s[0], s[1], s[2], s[3], 0);
  MIX4(s[0][0], s[0][1], s[0][2], s[0][3]);
  MIX4(s[1][0], s[1][1], s[1][2], s[1][3]);
  MIX4(s[2][0], s[2][1], s[2][2], s[2][3]);
  MIX4(s[3][0], s[3][1], s[3][2], s[3][3]);

  AES4_4x(s[0], s[1], s[2], s[3], 8);
  MIX4(s[0][0], s[0][1], s[0][2], s[0][3]);
  MIX4(s[1][0], s[1][1], s[1][2], s[1][3]);
  MIX4(s[2][0], s[2][1], s[2][2], s[2][3]);
  MIX4(s[3][0], s[3][1], s[3][2], s[3][3]);

  AES4_4x(s[0], s[1], s[2], s[3], 16);
  MIX4(s[0][0], s[0][1], s[0][2], s[0][3]);
  MIX4(s[1][0], s[1][1], s[1][2], s[1][3]);
  MIX4(s[2][0], s[2][1], s[2][2], s[2][3]);
  MIX4(s[3][0], s[3][1], s[3][2], s[3][3]);

  AES4_4x(s[0], s[1], s[2], s[3], 24);
  MIX4(s[0][0], s[0][1], s[0][2], s[0][3]);
  MIX4(s[1][0], s[1][1], s[1][2], s[1][3]);
  MIX4(s[2][0], s[2][1], s[2][2], s[2][3]);
  MIX4(s[3][0], s[3][1], s[3][2], s[3][3]);

  AES4_4x(s[0], s[1], s[2], s[3], 32);
  MIX4(s[0][0], s[0][1], s[0][2], s[0][3]);
  MIX4(s[1][0], s[1][1], s[1][2], s[1][3]);
  MIX4(s[2][0], s[2][1], s[2][2], s[2][3]);
  MIX4(s[3][0], s[3][1], s[3][2], s[3][3]);

  s[0][0] = _mm_xor_si128(s[0][0], LOAD(in));
  s[0][1] = _mm_xor_si128(s[0][1], LOAD(in + 16));
  s[0][2] = _mm_xor_si128(s[0][2], LOAD(in + 32));
  s[0][3] = _mm_xor_si128(s[0][3], LOAD(in + 48));
  s[1][0] = _mm_xor_si128(s[1][0], LOAD(in + 64));
  s[1][1] = _mm_xor_si128(s[1][1], LOAD(in + 80));
  s[1][2] = _mm_xor_si128(s[1][2], LOAD(in + 96));
  s[1][3] = _mm_xor_si128(s[1][3], LOAD(in + 112));
  s[2][0] = _mm_xor_si128(s[2][0], LOAD(in + 128));
  s[2][1] = _mm_xor_si128(s[2][1], LOAD(in + 144));
  s[2][2] = _mm_xor_si128(s[2][2], LOAD(in + 160));
  s[2][3] = _mm_xor_si128(s[2][3], LOAD(in + 176));
  s[3][0] = _mm_xor_si128(s[3][0], LOAD(in + 192));
  s[3][1] = _mm_xor_si128(s[3][1], LOAD(in + 208));
  s[3][2] = _mm_xor_si128(s[3][2], LOAD(in + 224));
  s[3][3] = _mm_xor_si128(s[3][3], LOAD(in + 240));

  TRUNCSTORE(out, s[0][0], s[0][1], s[0][2], s[0][3]);
  TRUNCSTORE(out + 32, s[1][0], s[1][1], s[1][2], s[1][3]);
  TRUNCSTORE(out + 64, s[2][0], s[2][1], s[2][2], s[2][3]);
  TRUNCSTORE(out + 96, s[3][0], s[3][1], s[3][2], s[3][3]);
#endif
}

void haraka512_8x(unsigned char *out, const unsigned char *in) {
#if defined(__VAES__) && defined(__AVX512F__) && defined(__AVX512VL__)
  __m512i ina0, ina1, ina2, ina3;
  __m512i inb0, inb1, inb2, inb3;
  LOAD_HARAKA512_4x_ZMM(in,       ina0, ina1, ina2, ina3);
  LOAD_HARAKA512_4x_ZMM(in + 256, inb0, inb1, inb2, inb3);
  __m512i a0 = ina0, a1 = ina1, a2 = ina2, a3 = ina3;
  __m512i b0 = inb0, b1 = inb1, b2 = inb2, b3 = inb3, tmp;

  AES4_ZMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 0);
  MIX4_ZMM(a0, a1, a2, a3);
  MIX4_ZMM(b0, b1, b2, b3);

  AES4_ZMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 8);
  MIX4_ZMM(a0, a1, a2, a3);
  MIX4_ZMM(b0, b1, b2, b3);

  AES4_ZMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 16);
  MIX4_ZMM(a0, a1, a2, a3);
  MIX4_ZMM(b0, b1, b2, b3);

  AES4_ZMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 24);
  MIX4_ZMM(a0, a1, a2, a3);
  MIX4_ZMM(b0, b1, b2, b3);

  AES4_ZMM_2x(a0, a1, a2, a3, b0, b1, b2, b3, 32);
  MIX4_ZMM(a0, a1, a2, a3);
  MIX4_ZMM(b0, b1, b2, b3);

  a0 = _mm512_xor_si512(a0, ina0);
  a1 = _mm512_xor_si512(a1, ina1);
  a2 = _mm512_xor_si512(a2, ina2);
  a3 = _mm512_xor_si512(a3, ina3);
  b0 = _mm512_xor_si512(b0, inb0);
  b1 = _mm512_xor_si512(b1, inb1);
  b2 = _mm512_xor_si512(b2, inb2);
  b3 = _mm512_xor_si512(b3, inb3);

  STORE_HARAKA512_4x_ZMM(out,       a0, a1, a2, a3);
  STORE_HARAKA512_4x_ZMM(out + 128, b0, b1, b2, b3);
#else
  haraka512_4x(out, in);
  haraka512_4x(out + 128, in + 256);
#endif
}
