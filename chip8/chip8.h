#ifndef __CHIP_8__
#define __CHIP_8__

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#define BOOL uint8_t
#define TRUE 1
#define FALSE 0

#ifdef DEBUG  // add -DDEBUG when gcc
#define p(...) printf(__VA_ARGS__);
#else
#define p(...)
#endif

#define MICROSECOND 1000000
#define TIMER_CLOCK_HZ 60
#define CHIP8_INSTRUCTION_HZ 600 // Chip8 is an interpreter, not real hardware, 
                                 // the CPU speed is different on different hardware.
                                 // common setting: 500 to 700 instructions per second
#define TIMER_PERIOD_US ((int)((1.0 / TIMER_CLOCK_HZ) * MICROSECOND))
#define INSTRUCTION_PERIOD_US ((int)((1.0 / CHIP8_INSTRUCTION_HZ) * MICROSECOND))

#define CHIP8_PROGRANM_ADDR_BEGIN 0x200
#define MEM_MAX_SIZE 0x1000  // byte, 4096
                           // 2048 1024 512 256 | 128 64 32 16 | 8 4 2 1
#define PROGRAM_MAX_SIZE (MEM_MAX_SIZE - CHIP8_PROGRANM_ADDR_BEGIN)
#define REG_GENERAL_NUM 16
#define STACK_MAX_SIZE 16
#define DISPLAY_MAX_ROWS 32
#define DISPLAY_MAX_COLS 64
#define KEYBOARD_SIZE 16  // 0~F

struct chip8_interpreter_emulator{
    // -- memory
    uint8_t memory[MEM_MAX_SIZE];

    // -- registers
    // 1. accessable to the program
    uint8_t V[REG_GENERAL_NUM];
    uint16_t I;  // this register is generally used to store memory addresses

    uint8_t delay_timer;
    uint8_t sound_timer;
    // 2. not accessable to the program
    uint16_t PC;  // store the currently executing address

    // -- stack
    uint16_t stack[STACK_MAX_SIZE];
    uint8_t SP;  // unlike now, SP is not a pointer in chip8

    // -- display
    // 屏幕和键盘都应与外界建立映射
    // 真实的chip8应该是将绘图通过调用硬件指令输出到屏幕，
    // 但是现在我们只能先记录屏幕状态，然后通过第三方库输出到屏幕
    // 问：应该使用什么类型存储display
    uint8_t display[DISPLAY_MAX_ROWS][DISPLAY_MAX_COLS];
    BOOL draw_flag; // true: draw screen

    // -- keyboard
    // true means the button press
    BOOL keyboard[KEYBOARD_SIZE];
    BOOL wait_key_press_flag; // true: wait for a key press.
                              // for Fx0A instruction
    uint8_t x_Fx0A;
};

void chip8_init();
void chip8_tick();
void chip8_instruction_execute();
void chip8_loadgame();
void chip8_exec_intruction_Fx0A();

#endif // !__CHIP_8__