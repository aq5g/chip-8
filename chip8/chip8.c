#include "chip8.h"
#include <stdint.h>

/*
 Note: Only Chip-8(32*64) is implemented, 
 Chip-8 (64*64), SuperChip and MegaChip8 are not implemented,
 so some demos and games are not suitable.
 */

/*
 要实现chip8模拟器，还需要3个部分
 屏幕映射、键盘映射、时钟
 这3部分放到外部来实现
 而在实现时，还需要一些状态变量辅助(draw_flag、wait_key_press_flag)
 */

#define unknown_instruction(high, low) \
    do { \
        fprintf(stderr, "Unknown instruction: 0x%x %x\n", high, low); \
        exit(1); \
    } while (0)


#define FONTSET_ADDRESS_BEGIN 0x000
#define FONTSET_BYTES_PER_CHAR 5
#define FONTSET_SIZE (FONTSET_BYTES_PER_CHAR * 16)

uint8_t chip8_fontset[FONTSET_SIZE] = 
{ 
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F 
};
struct chip8_interpreter_emulator chip8_emu;

void draw_sprite(int, int, int);

void
chip8_init(){
    // -- clear
    if( !memset(&chip8_emu, 0, sizeof(struct chip8_interpreter_emulator)) ){
        exit(1);
    }
    // -- init
    chip8_emu.PC = CHIP8_PROGRANM_ADDR_BEGIN;
    for(int i=0; i < FONTSET_SIZE; i++){
        chip8_emu.memory[FONTSET_ADDRESS_BEGIN+i] = chip8_fontset[i];
    }
    chip8_emu.draw_flag = TRUE;
    chip8_emu.wait_key_press_flag = FALSE;

    srand(time(NULL));
}

void
chip8_tick(){
    if(chip8_emu.delay_timer > 0){
        chip8_emu.delay_timer --;
    }
    if(chip8_emu.sound_timer > 0){
        // as long as ST's value is greater than zero, the Chip-8 buzzer will sound
        // todo: make sound
        chip8_emu.sound_timer --;
    }
}

static void print_state() {
    printf("------------------------------------------------------------------\n");
    printf("\n");

    printf("V0: 0x%02x  V4: 0x%02x  V8: 0x%02x  VC: 0x%02x\n", 
        chip8_emu.V[0], chip8_emu.V[4], chip8_emu.V[8], chip8_emu.V[12]);
    printf("V1: 0x%02x  V5: 0x%02x  V9: 0x%02x  VD: 0x%02x\n",
        chip8_emu.V[1], chip8_emu.V[5], chip8_emu.V[9], chip8_emu.V[13]);
    printf("V2: 0x%02x  V6: 0x%02x  VA: 0x%02x  VE: 0x%02x\n",
        chip8_emu.V[2], chip8_emu.V[6], chip8_emu.V[10], chip8_emu.V[14]);
    printf("V3: 0x%02x  V7: 0x%02x  VB: 0x%02x  VF: 0x%02x\n",
        chip8_emu.V[3], chip8_emu.V[7], chip8_emu.V[11], chip8_emu.V[15]);

    printf("\n");
    printf("PC: 0x%04x\n", chip8_emu.PC);
    printf("\n");
    printf("\n");
}

void
chip8_instruction_execute(){
    uint8_t highbyte = chip8_emu.memory[chip8_emu.PC];
    uint8_t kk = chip8_emu.memory[chip8_emu.PC+1];
    chip8_emu.PC += 2;  // Note: The subsequent modifications are based on +2
    uint8_t opcode = highbyte >> 4;
    uint16_t nnn = highbyte;
    nnn = ( nnn << 8 | kk ) & 0xFFF;
    uint8_t x = highbyte & 0x0F;
    uint8_t y = kk >> 4;
    uint8_t n = kk & 0x0F;

#ifdef DEBUG 
    printf("PC: 0x%04x Op: 0x%04x\n", chip8_emu.PC, highbyte << 8 | kk);
#endif

    switch(opcode){
    case 0x0:
        switch (nnn){
        case 0xE0:
            p("Clear the screen\n");
            memset(chip8_emu.display, 0, sizeof(chip8_emu.display));
            chip8_emu.draw_flag = TRUE;
            break;
        case 0xEE:
            p("ret\n");
            if (chip8_emu.SP == 0){
                exit(1);
            }else{
                chip8_emu.SP--;
                chip8_emu.PC = chip8_emu.stack[chip8_emu.SP];
            }
            break;
        default:
            chip8_emu.PC = nnn;
            break;
        }
        break;
    case 0x1:
        p("Jump to address 0x%x\n", nnn);
        chip8_emu.PC = nnn;
        break;
    case 0x2:
        p("Call address 0x%x\n", nnn);
        // Note: The pc has pointed to the next instruction
        // chip8_emu.stack[chip8_emu.SP] = chip8_emu.PC + 2;
        chip8_emu.stack[chip8_emu.SP] = chip8_emu.PC;
        chip8_emu.SP++;
        chip8_emu.PC = nnn;
        break;
    case 0x3:
        p("Skip next instruction if 0x%x == 0x%x\n", chip8_emu.V[x], kk);
        if( chip8_emu.V[x] == kk ){
            chip8_emu.PC += 2;
        }
        break;
    case 0x4:
        p("Skip next instruction if 0x%x != 0x%x\n", chip8_emu.V[x], kk);
        if( chip8_emu.V[x] != kk ){
            chip8_emu.PC += 2;
        }
        break;
    case 0x5:
        p("Skip next instruction if 0x%x == 0x%x\n", chip8_emu.V[x], chip8_emu.V[y]);
        if ( n != 0 ){
            unknown_instruction(highbyte, kk);
        }
        if( chip8_emu.V[x] == chip8_emu.V[y] ){
            chip8_emu.PC += 2;
        }
        break;
    case 0x6:
        p("Set V[0x%x] to 0x%x\n", x, kk);
        chip8_emu.V[x] = kk;
        break;
    case 0x7:
        p("Set V[0x%d] to V[0x%d] + 0x%x\n", x, x, kk);
        chip8_emu.V[x] += kk;
        break;
    case 0x8:
        switch (n){
            case 0x0:
                p("V[0x%x] = V[0x%x] = 0x%x\n", x, y, chip8_emu.V[y]);
                chip8_emu.V[x] = chip8_emu.V[y];
                break;
            case 0x1:
                p("V[0x%x] |= V[0x%x] = 0x%x\n", x, y, chip8_emu.V[y]);
                chip8_emu.V[x] = chip8_emu.V[x] | chip8_emu.V[y] ;
                break;
            case 0x2:
                p("V[0x%x] &= V[0x%x] = 0x%x\n", x, y, chip8_emu.V[y]);
                chip8_emu.V[x] = chip8_emu.V[x] & chip8_emu.V[y] ;
                break;
            case 0x3:
                p("V[0x%x] ^= V[0x%x] = 0x%x\n", x, y, chip8_emu.V[y]);
                chip8_emu.V[x] = chip8_emu.V[x] ^ chip8_emu.V[y] ;
                break;
            case 0x4:{
                p("V[0x%x] = V[0x%x] + V[0x%x] = 0x%x + 0x%x\n", x, x, y, chip8_emu.V[x], chip8_emu.V[y]);
                int result = (int)chip8_emu.V[x] + (int)chip8_emu.V[y];
                chip8_emu.V[0xF] = (result > 255) ? 1 : 0;
                chip8_emu.V[x] = chip8_emu.V[x] + chip8_emu.V[y];
            }
                break;
            case 0x5:
                p("V[0x%x] = V[0x%x] - V[0x%x] = 0x%x - 0x%x\n", x, x, y, chip8_emu.V[x], chip8_emu.V[y]);
                // Note: Signed number vs Unsigned
                if (chip8_emu.V[x] > chip8_emu.V[y]){
                    chip8_emu.V[0xF] = 1;
                }else{
                    chip8_emu.V[0xF] = 0;
                }
                chip8_emu.V[x] -= chip8_emu.V[y];
                break;
            case 0x6:
                p("V[0x%x] = V[0x%x] >> 1 = 0x%x >> 1\n", x, x, chip8_emu.V[x]);
                chip8_emu.V[0xF] = chip8_emu.V[x] & 0x1;
                chip8_emu.V[x] = chip8_emu.V[x] >> 1;  // V[x]/2
                break;
            case 0x7:
                p("V[0x%x] = V[0x%x] - V[0x%x] = 0x%x - 0x%x\n", x, y, x, chip8_emu.V[y], chip8_emu.V[x]);
                // Note: Signed number vs Unsigned
                if (chip8_emu.V[y] > chip8_emu.V[x]){
                    chip8_emu.V[0xF] = 1;
                }else{
                    chip8_emu.V[0xF] = 0;
                }
                chip8_emu.V[x] = chip8_emu.V[y] - chip8_emu.V[x];
                break;
            case 0xE:
                p("V[0x%x] = V[0x%x] << 1 = 0x%x << 1\n", x, x, chip8_emu.V[x]);
                chip8_emu.V[0xF] = ( chip8_emu.V[x] >> 7 ) & 0x1;
                chip8_emu.V[x] = chip8_emu.V[x] << 1;
                break;
            default:
                unknown_instruction(highbyte, kk);
                break;
        }
        break;
    case 0x9:
        if ( n != 0 ){
            unknown_instruction(highbyte, kk);
        }
        p("Skip next instruction if 0x%x != 0x%x\n", chip8_emu.V[x], chip8_emu.V[y]);
        if( chip8_emu.V[x] != chip8_emu.V[y] ){
            chip8_emu.PC += 2;
        }
        break;
    case 0xA:
        p("Set I to 0x%x\n", nnn);
        chip8_emu.I = nnn;
        break;
    case 0xB:
        p("Jump to 0x%x + V[0] (0x%x)\n", nnn, chip8_emu.V[0]);
        chip8_emu.PC = nnn + chip8_emu.V[0];
        break;
    case 0xC:
        p("V[0x%x] = random byte\n", x);
        chip8_emu.V[x] = (uint8_t)(rand()%256) & kk;
        break;
    case 0xD:
        p("Draw sprite at (V[0x%x], V[0x%x]) = (0x%x, 0x%x) of height %d", 
               x, y, chip8_emu.V[x], chip8_emu.V[y], n);
        draw_sprite(chip8_emu.V[x], chip8_emu.V[y], n);
        chip8_emu.draw_flag = TRUE;
        break;
    case 0xE:
        switch (kk){
        case 0x9E:
            p("Skip next instruction if key[%d] is pressed\n", x);
            if( chip8_emu.keyboard[ chip8_emu.V[x] ] ){
                chip8_emu.PC += 2;
            }
            break;
        case 0xA1:
            p("Skip next instruction if key[%d] is NOT pressed\n", x);
            if( !chip8_emu.keyboard[ chip8_emu.V[x] ] ){
                chip8_emu.PC += 2;
            }
            break;
        default:
            unknown_instruction(highbyte, kk);
            break;
        }
        break;
    case 0xF:
        switch (kk){
        case 0x07:
            p("V[0x%x] = delay timer = %d\n", x, chip8_emu.delay_timer);
            chip8_emu.V[x] = chip8_emu.delay_timer;
            break;
        case 0x0A:
            printf("Wait for key instruction\n");
            chip8_emu.wait_key_press_flag = TRUE;
            chip8_emu.x_Fx0A = x;
        //     while(TRUE){
        //         for(uint8_t key_index = 0; key_index < KEYBOARD_SIZE; key_index++){
        //             if ( chip8_emu.keyboard[key_index] ){
        //                 chip8_emu.V[x] = key_index;
        //                 goto KEY_PRESS;
        //             }
        //         }
        //     }
        // KEY_PRESS:
            break;
        case 0x15:
            p("delay timer = V[0x%x] = %d\n", x, chip8_emu.V[x]);
            chip8_emu.delay_timer = chip8_emu.V[x];
            break;
        case 0x18:
            p("sound timer = V[0x%x] = %d\n", x, chip8_emu.V[x]);
            chip8_emu.sound_timer = chip8_emu.V[x];
            break;
        case 0x1E:
            p("I = I + V[0x%x] = 0x%x + 0x%x\n", x, chip8_emu.I, chip8_emu.V[x]);
            chip8_emu.V[0xF] = (chip8_emu.I + chip8_emu.V[x] > 0xFFF) ? 1 : 0;
            chip8_emu.I += chip8_emu.V[x];
            break;
        case 0x29:
            p("I = location of font for character V[0x%x] = 0x%x\n", x, chip8_emu.V[x]);
            chip8_emu.I = FONTSET_ADDRESS_BEGIN + (uint16_t)chip8_emu.V[x] * FONTSET_BYTES_PER_CHAR;
            break;
        case 0x33:{
            p("Store BCD for %d starting at address 0x%x\n", chip8_emu.V[x], chip8_emu.I);
            uint8_t num = chip8_emu.V[x];
            chip8_emu.memory[chip8_emu.I] = num / 100;
            num = num % 100;
            chip8_emu.memory[chip8_emu.I + 1] = num / 10;
            chip8_emu.memory[chip8_emu.I + 2] = num % 10;
            }
            break;
        case 0x55:
            p("Copy sprite from registers 0 to 0x%x into memory at address 0x%x\n", x, chip8_emu.I);
            for (int i = 0; i <= x; i++){
                chip8_emu.memory[chip8_emu.I + i] = chip8_emu.V[i];
            }
            chip8_emu.I += x + 1;
            break;
        case 0x65:
            p("Copy sprite from memory at address 0x%x into registers 0 to 0x%x\n", x, chip8_emu.I);
            for (int i = 0; i <= x; i++){
                chip8_emu.V[i] = chip8_emu.memory[chip8_emu.I + i];
            }
            chip8_emu.I += x + 1;
            break;
        default:
            unknown_instruction(highbyte, kk);
            break;
        }
        break;
    default:
        unknown_instruction(highbyte, kk);
        break;
    }
#ifdef DEBUG
    print_state();
#endif
}

void
chip8_exec_intruction_Fx0A(){
    for(uint8_t key_index = 0; key_index < KEYBOARD_SIZE; key_index++){
        if ( chip8_emu.keyboard[key_index] ){
            chip8_emu.V[chip8_emu.x_Fx0A] = key_index;
            chip8_emu.wait_key_press_flag = FALSE;
            break;
        }
    }
}

void
draw_sprite(int x, int y, int n){
    // Note: On the screen, the horizontal direction is the x-axis 
    // and the vertical direction is the y-axis.
    // So, location (x, y) means display[y][x]
    uint8_t sprite_byte;
    uint8_t new_display_pixel;
    chip8_emu.V[0xF] = 0x0;
    int current_y, current_x;
    for(int row=0; row < n; row++){
        sprite_byte = chip8_emu.memory[chip8_emu.I + row];
        current_y = ( y + row ) % DISPLAY_MAX_ROWS;
        for(int col=0; col < 8; col++){ // width is always fixed at 8 pixels
            new_display_pixel = sprite_byte & 0x01;
            current_x = ( x + 7 - col ) % DISPLAY_MAX_COLS;
            if ( chip8_emu.display[current_y][current_x] == 0x1 && new_display_pixel == 0x1 ){
                chip8_emu.V[0xF] = 0x1;
            }
            chip8_emu.display[current_y][current_x] ^= new_display_pixel;
            sprite_byte >>= 1;
        }
    }
}

void 
chip8_loadgame(char *game) {
    FILE *fgame;

    fgame = fopen(game, "rb");
    
    if (NULL == fgame) {
        fprintf(stderr, "Unable to open game: %s\n", game);
        exit(1);
    }

    fread(&chip8_emu.memory[0x200], 1, PROGRAM_MAX_SIZE, fgame);

    fclose(fgame);
}
