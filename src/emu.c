#include <stdbool.h>
#include <errno.h>
#include "uces.h"
#include "libasm.h"
#include "cpu.h"
#include "dev.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_main.h>

bool is_screen_initialized = false;
SDL_Renderer *screen_ren;
SDL_Window *screen_win;
SDL_Texture *screen_tex;
uint32_t screen_buf[WIDTH * HEIGHT];
VM vm;

void usage(char *prog) {
    fprintf(stderr, "usage: %s <binary UCES executable>\n", prog);
}

#define PWIDTH 800
#define PHEIGHT 600
#define PFONT_SIZE 8

static SDL_Renderer *profiler_ren;
static SDL_Window *profiler_win;
static void print_text(float x, float y, char *str, float r, float g, float b, float a) {
    SDL_SetRenderDrawColor(profiler_ren, 255 * r, 255 * g, 255 * b, 255 * a);
    SDL_RenderDebugText(profiler_ren, x, y, str);
}
static float text_width(char *str) {
    return strlen(str) * 8;
}
static void draw_rectangle(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
    SDL_SetRenderDrawColor(profiler_ren, 255 * r, 255 * g, 255 * b, 255 * a);
    SDL_FRect rect = (SDL_FRect) {.x=x0, .y=y0, .w=x1 - x0, .h=y1 - y0};
    SDL_RenderRect(profiler_ren, &rect);
}
static void draw_line(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
    SDL_SetRenderDrawColor(profiler_ren, 255 * r, 255 * g, 255 * b, 255 * a);
    SDL_RenderLine(profiler_ren, x0, y0, x1, y1);
}


#define SDL_WRAP(msg, ...) do { \
    if ((__VA_ARGS__)) {\
        fprintf(stderr, msg, SDL_GetError());\
        exit(1); \
    }} while(0)

static bool should_halt = false;

void process_sdl_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            should_halt = true;
            break;
        case SDL_EVENT_KEY_DOWN:
            break;
        }
    }
}

int main(int argc, char **argv) {
    s32 botest;
    memcpy(&botest, "ABCD", 4);
    if (botest != 0x44434241) {
        fprintf(stderr, "Sorry, this software doesn't support big-endian systems.\n");
        return 1;
    }
    if (argc != 2) {
        usage(argv[0]);
        fprintf(stderr, "Expected 1 argument but got %d\n", argc-1);
        return 2;
    }
    // size_t program_size;
    // u8 *program = read_file(argv[1], &program_size);
    // if (!program) panic("Failed to read program.\n", NULL);
    // if (program_size > MEMSIZE) panic("Program too big:\n\tProgram size is {"CSize_Fmt"}, while Memory size is {"CSize_Fmt"}", CSIZE_FORMAT(program_size), CSIZE_FORMAT(MEMSIZE));
    vm.memory = calloc(1, MEMSIZE);
    {
        FILE *fptr = fopen(argv[1], "rb");
        if (fptr == NULL)
            panic("Couldn't open program file '%s': %s", argv[1], strerror(errno));
        size_t hmread = fread(vm.memory, 1, MEMSIZE, fptr);
        if (hmread == MEMSIZE)
            warning("Program size has bytes >=memory capacity, memory capacity is "CSize_Fmt"(%x)", CSIZE_FORMAT(MEMSIZE), MEMSIZE);
        fclose(fptr);
    }
    vm.memory_size = MEMSIZE;
    vm.sreg.r.mm_start = 0;
    vm.sreg.r.mm_size = 0xFFFFFFFF;
    vm.sreg.array[3] = 0; // flags
    memset(vm.sreg.r.interruptions, 0, sizeof(vm.sreg.r.interruptions));
    // memcpy(vm.memory, program, program_size);
    // free(program);
    int status;
    if (init_dev() != 0) {
        fprintf(stderr, "Failed to initialize virtual devices :(\n");
        return 1;
    }
    if (PROF == 1) {
        SDL_WRAP("Failed to initialize SDL: %s\n", SDL_Init(SDL_INIT_VIDEO) < 0);
        profiler_win = SDL_CreateWindow("UCES Profiler", PWIDTH, PHEIGHT, 0);
        SDL_WRAP("Failed to open %d x %d window: %s\n", PWIDTH, PHEIGHT, !profiler_win);
        profiler_ren = SDL_CreateRenderer(profiler_win, NULL);
        SDL_WRAP("Failed to create renderer: %s\n", !profiler_ren);
    }
    for (;;) {
        if (PROF == 1) {
            // BeginDrawing();
            Prof_Begin(frame);
            SDL_SetRenderDrawColor(profiler_ren, 0, 0, 0, 255);
            SDL_RenderClear(profiler_ren);
        }
        if (is_screen_initialized || PROF == 1) {
            process_sdl_events();
        }
        if (should_halt) goto halt;
        if (cpu_run(512)) goto halt;
        if (PROF == 1) {
            Prof_End;
            Prof_draw(0, 0, PWIDTH, PHEIGHT, PFONT_SIZE, 2, print_text, text_width, draw_rectangle);
            Prof_draw_graph(0, 0, 2.0, 8.0, draw_line);
            SDL_RenderPresent(profiler_ren);
            Prof_update(1); // Recording
        }
    }
    halt:;
}
