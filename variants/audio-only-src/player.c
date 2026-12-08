#include <stdint.h>
#include "media.h"

#define CLOCK 0x40000000u
#define PWM0 0x4001c000u
#define REG(base, off) (*(volatile uint32_t *)((base) + (off)))
#define SPEAKER 0u
#define PWM_IRQ 28u
#define CHUNK 256u
#define DISCONNECTED UINT32_MAX
extern uint32_t __stack_top, __bss_start, __bss_end;
extern const uint8_t audio_data[AUDIO_SIZE];
static _Alignas(4) uint16_t dma[2][CHUNK * 2];
static uint32_t pos;
static int level;
static unsigned step, previous;
static unsigned silent_halves;
static volatile unsigned finished;
static void fault(void) { for (;;) __asm volatile("wfe"); }
static void enable_irq(unsigned irq) { REG(0xe000e100u, (irq / 32) * 4) = 1u << (irq % 32); }
static void fill(unsigned half)
{
    if (pos >= SAMPLE_COUNT) silent_halves |= 1u << half;
    for (unsigned i = 0; i < CHUNK; ++i) {
        if (pos >= SAMPLE_COUNT) {
            unsigned duty = PWM_TOP / 2;
            dma[half][2*i] = (uint16_t)((previous + duty) / 2u);
            dma[half][2*i+1] = (uint16_t)duty;
            previous = duty;
            continue;
        }
        unsigned bit = pos * 3u, byte = bit >> 3, shift = bit & 7u;
        unsigned window = audio_data[byte] | (unsigned)audio_data[byte + 1] << 8;
        unsigned code = (window >> shift) & 7u;
        ++pos;
        unsigned mag = code & 3u;
        int delta = (int)(step * (1u + 2u * mag) / 4u);
        level -= level / 256;
        level += (code & 4u) ? -delta : delta;
        if (level < -32768) level = -32768;
        if (level > 32767) level = 32767;
        static const unsigned gain[4] = {224,248,296,384};
        step = step * gain[mag] / 256u;
        if (step < 32) step = 32;
        if (step > 16384) step = 16384;
        unsigned duty = ((unsigned)(level + 32768) * PWM_TOP + 32768u) >> 16;
        dma[half][2*i] = (uint16_t)((previous + duty) / 2u);
        dma[half][2*i+1] = (uint16_t)duty;
        previous = duty;
    }
    __asm volatile("dmb" ::: "memory");
}
void pwm_irq(void)
{
    for (unsigned h = 0; h < 2; ++h) {
        if (!REG(PWM0, 0x110 + 4 * h)) continue;
        REG(PWM0, 0x110 + 4 * h) = 0;
        if (silent_halves == 3) {
            finished = 1;
            __asm volatile("sev" ::: "memory");
            return;
        }
        fill(h);
    }
}
static void audio_start(void)
{
    pos=0; level=0; step=128; previous=PWM_TOP/2; fill(0); fill(1);
    REG(0x50000000u,0x700u)=3u | (3u << 8);
    REG(0x50000000u,0x50cu)=1u;
    REG(PWM0,0x560)=SPEAKER;
    for(unsigned c=1;c<4;++c) REG(PWM0,0x560+4*c)=DISCONNECTED;
    REG(PWM0,0x508)=PWM_TOP; REG(PWM0,0x514)=0xffff;
    for(unsigned h=0;h<2;++h) { unsigned o=0x520+0x20*h; REG(PWM0,o)=(uintptr_t)dma[h]; REG(PWM0,o+4)=CHUNK*2; REG(PWM0,o+8)=PWM_PERIODS/2-1; REG(PWM0,0x110+4*h)=0; }
    REG(PWM0,0x304)=(1u<<4)|(1u<<5); REG(PWM0,0x500)=1; enable_irq(PWM_IRQ);
    REG(PWM0,0x008)=1;
}
void reset_handler(void)
{
    for(uint32_t *p=&__bss_start;p<&__bss_end;++p)*p=0;
    REG(CLOCK,0)=1; while(!REG(CLOCK,0x100)){}
    audio_start();
    while (!finished) __asm volatile("wfe" ::: "memory");
    REG(PWM0, 0x308) = (1u << 4) | (1u << 5);
    REG(PWM0, 0x104) = 0;
    REG(PWM0, 0x004) = 1;
    while (!REG(PWM0, 0x104)) {}
    REG(PWM0, 0x500) = 0;
    fault(); /* The board's reset button replays the track. */
}
__attribute__((section(".vectors"),used))
static const uintptr_t vectors[16+48] = {
 [0]=(uintptr_t)&__stack_top,[1]=(uintptr_t)reset_handler,
 [2]=(uintptr_t)fault,[3]=(uintptr_t)fault,[4]=(uintptr_t)fault,[5]=(uintptr_t)fault,[6]=(uintptr_t)fault,
 [16+PWM_IRQ]=(uintptr_t)pwm_irq
};
