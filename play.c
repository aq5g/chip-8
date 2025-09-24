#include "chip8/chip8.h"
#include <GL/gl.h>
#include <GL/glut.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdint.h>

// chip8 display is too small, so enlarge
#define CHIP8_PIXEL_MAGNIFICATION_TIMES 5
#define BLACK 0
#define WHITE 255
#define SCREEN_ROWS (DISPLAY_MAX_ROWS * CHIP8_PIXEL_MAGNIFICATION_TIMES)
#define SCREEN_COLS (DISPLAY_MAX_COLS * CHIP8_PIXEL_MAGNIFICATION_TIMES)
uint8_t screen[SCREEN_ROWS][SCREEN_COLS][3];

extern struct chip8_interpreter_emulator chip8_emu;

struct timeval last_timer_time;
struct timeval last_instruction_time;

int
timediff_us(struct timeval *end, struct timeval *start) {
    int diff =  (end->tv_sec - start->tv_sec) * MICROSECOND +
                (end->tv_usec - start->tv_usec);
    return diff;
}

void 
screen_init() {
    memset(screen, BLACK, sizeof(screen));
    glClear(GL_COLOR_BUFFER_BIT);
}

int
keymap(unsigned char k) {
    switch (k) {
        case '1': return 0x1;
        case '2': return 0x2;
        case '3': return 0x3;
        case '4': return 0xc;

        case 'q': return 0x4;
        case 'w': return 0x5;
        case 'e': return 0x6;
        case 'r': return 0xd;

        case 'a': return 0x7;
        case 's': return 0x8;
        case 'd': return 0x9;
        case 'f': return 0xe;
                
        case 'z': return 0xa;
        case 'x': return 0x0;
        case 'c': return 0xb;
        case 'v': return 0xf;

        default:  return -1;
    }
}

void
keypress(unsigned char k, int x, int y) {
    (void) x; (void) y;

    int index = keymap(k);
    if (index >= 0) { chip8_emu.keyboard[index] = 1; }
}

void
keyrelease(unsigned char k, int x, int y) {
    (void) x; (void) y;

    int index = keymap(k);
    if (index >= 0) { chip8_emu.keyboard[index] = 0; }
}

void
set_screen_pixel_color(int row, int col, uint8_t color) {
    // (0, 0)
    // chip8: Top left corner, openGL: Lower left corner
    row = SCREEN_ROWS - 1 - row;
    screen[row][col][0] = screen[row][col][1] = screen[row][col][2] = color;
}

void
set_screen_cell_color(int row, int col, uint8_t color) {
    int pixel_row = row * CHIP8_PIXEL_MAGNIFICATION_TIMES;
    int pixel_col = col * CHIP8_PIXEL_MAGNIFICATION_TIMES;
    int drow, dcol;

    for (drow = 0; drow < CHIP8_PIXEL_MAGNIFICATION_TIMES; drow++) {
        for (dcol = 0; dcol < CHIP8_PIXEL_MAGNIFICATION_TIMES; dcol++) {
            set_screen_pixel_color(pixel_row + drow, pixel_col + dcol, color);
        }
    }
}

void
draw() {
    int row, col;

    glClear(GL_COLOR_BUFFER_BIT);
    for (row = 0; row < DISPLAY_MAX_ROWS; row++) {
        for (col = 0; col < DISPLAY_MAX_COLS; col++) {
            set_screen_cell_color(row, col, chip8_emu.display[row][col] ? WHITE : BLACK);
        }
    }
    glDrawPixels(SCREEN_COLS, SCREEN_ROWS, GL_RGB, GL_UNSIGNED_BYTE, 
                (void *) screen);
    glutSwapBuffers(); 
}

void
loop() {
    struct timeval start_time;
    gettimeofday(&start_time, NULL);

    // if (timediff_us(&start_time, &last_instruction_time) >= INSTRUCTION_PERIOD_US){
    //     if (chip8_emu.wait_key_press_flag){
    //         chip8_exec_intruction_Fx0A();
    //     }else{
    //         chip8_instruction_execute();
    //         last_instruction_time = start_time;
    //     }
    // }
    if (chip8_emu.wait_key_press_flag){
        chip8_exec_intruction_Fx0A();
    }else if (timediff_us(&start_time, &last_instruction_time) >= INSTRUCTION_PERIOD_US){
        chip8_instruction_execute();
        last_instruction_time = start_time;
    }
    if (timediff_us(&start_time, &last_timer_time) >= TIMER_PERIOD_US) {
        chip8_tick();
        last_timer_time = start_time;
    }
    if (chip8_emu.draw_flag) {
        draw();
        chip8_emu.draw_flag = FALSE;
    }

    struct timeval end_time;
    gettimeofday(&end_time, NULL);
    int elapsed_us = timediff_us(&end_time, &start_time);
    int sleep_us;
    if (chip8_emu.wait_key_press_flag){
        // If we are waiting for the key press, 
        // we want the loop to be as fast as possible, 
        // but we still have to give up the CPU.
        sleep_us = 1000 - elapsed_us;
    }else{
        sleep_us = INSTRUCTION_PERIOD_US - elapsed_us;
    }
    if (sleep_us > 0) {
        usleep(sleep_us);
    }
}

void
reshape_window(GLsizei w, GLsizei h) {
    (void) w; (void) h;
}

int main(int argc, char **argv) {

    if (argc != 2) {
        fprintf(stderr, "Usage: ./play <game>\n");
        exit(2);
    }

    // -- Setup Chip8
    chip8_init();
    chip8_loadgame(argv[1]);
    p("-- Chip-8 setup\n")

    // -- Setup OpenGL
    glutInit(&argc, argv);          
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(SCREEN_COLS, SCREEN_ROWS);
    glutInitWindowPosition(0, 0);
    glutCreateWindow("Chip-8");

    glutDisplayFunc(draw);
    // chip8 emulator should be running all the time
    // glutIdleFunc means call loop func when idle, this is completely reasonable
    glutIdleFunc(loop);
    glutReshapeFunc(reshape_window);

    glutKeyboardFunc(keypress);
    glutKeyboardUpFunc(keyrelease);

    screen_init();
    gettimeofday(&last_timer_time, NULL);
    gettimeofday(&last_instruction_time, NULL);

    p("-- glutMainLoop\n");
    // -- Run the emulator
    glutMainLoop();  

    return 0;
}
