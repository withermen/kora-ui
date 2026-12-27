/* Optional freestanding 4x MSAA resolve. Truncate at each pair like k_mix.
   No allocator, compiler runtime dispatch, or dependence on a window system. */
#include <stdint.h>
#if defined(__AVX2__)
#include <immintrin.h>
#elif defined(__SSE2__)
#include <emmintrin.h>
#elif defined(__ARM_NEON)
#include <arm_neon.h>
#endif
static inline uint32_t half_rgb(uint32_t a, uint32_t b) {
    return (a & b) + (((a ^ b) >> 1) & 0x7f7f7f7fu);
}
#if defined(__SSE2__)
static inline __m128i mid(__m128i a, __m128i b) {
    return _mm_sub_epi8(_mm_avg_epu8(a,b),_mm_and_si128(_mm_xor_si128(a,b),_mm_set1_epi8(1)));
}
#endif
#if defined(__AVX2__)
static inline __m256i mid8(__m256i a, __m256i b) {
    return _mm256_sub_epi8(_mm256_avg_epu8(a,b),_mm256_and_si256(_mm256_xor_si256(a,b),_mm256_set1_epi8(1)));
}
#endif
void kora_resolve_row(uint32_t *dst, const uint32_t *p, int64_t n) {
#if defined(__AVX2__)
    for (; n>=8; n-=8,p+=32,dst+=8) {
        __m256i q=_mm256_setr_epi32(0,4,8,12,16,20,24,28);
        __m256i a=_mm256_i32gather_epi32((const int*)p,q,4);
        __m256i b=_mm256_i32gather_epi32((const int*)(p+1),q,4);
        __m256i c=_mm256_i32gather_epi32((const int*)(p+2),q,4);
        __m256i d=_mm256_i32gather_epi32((const int*)(p+3),q,4);
        _mm256_storeu_si256((__m256i*)dst,_mm256_or_si256(mid8(mid8(a,b),mid8(c,d)),_mm256_set1_epi32(-16777216)));
    }
#endif
#if defined(__SSE2__)
    for (; n>=4; n-=4,p+=16,dst+=4) {
        __m128i a=_mm_loadu_si128((const __m128i*)p);
        __m128i b=_mm_loadu_si128((const __m128i*)(p+4));
        __m128i c=_mm_loadu_si128((const __m128i*)(p+8));
        __m128i d=_mm_loadu_si128((const __m128i*)(p+12));
        __m128i x=_mm_unpacklo_epi32(a,b), y=_mm_unpacklo_epi32(c,d);
        __m128i u=_mm_unpackhi_epi32(a,b), v=_mm_unpackhi_epi32(c,d);
        __m128i ab=mid(_mm_unpacklo_epi64(x,y),_mm_unpackhi_epi64(x,y));
        __m128i cd=mid(_mm_unpacklo_epi64(u,v),_mm_unpackhi_epi64(u,v));
        _mm_storeu_si128((__m128i*)dst,_mm_or_si128(mid(ab,cd),_mm_set1_epi32(-16777216)));
    }
#elif defined(__ARM_NEON)
    for (; n>=4; n-=4,p+=16,dst+=4) {
        uint32x4x4_t t=vld4q_u32(p);
        uint8x16_t a=vhaddq_u8(vreinterpretq_u8_u32(t.val[0]),vreinterpretq_u8_u32(t.val[1]));
        uint8x16_t b=vhaddq_u8(vreinterpretq_u8_u32(t.val[2]),vreinterpretq_u8_u32(t.val[3]));
        vst1q_u32(dst,vorrq_u32(vreinterpretq_u32_u8(vhaddq_u8(a,b)),vdupq_n_u32(0xff000000)));
    }
#endif
    while (n-->0) {
        *dst++=0xff000000u | half_rgb(half_rgb(p[0],p[1]),half_rgb(p[2],p[3]));
        p+=4;
    }
}
