#include "dev.h"
#include "cpu.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>


static void dmem_poke8(u32 addr, u8 value) {
    if (DBG >= 2)
        fprintf(stderr, "[DEBUG] MWrite8 %02X -> %08X\n", value, addr);
    if (addr < vm.memory_size) {
        vm.memory[addr] = value;
    }
}

static void dmem_peek8(u32 addr, u8 *result) {
    if (addr < vm.memory_size) {
        *result = vm.memory[addr];
    }
    else {
        *result = 0;
    }
    if (DBG >= 2)
        fprintf(stderr, "[DEBUG] MRead8 %08X -> %02X\n", addr, *result);
}

static void dmem_poke32(u32 addr, u32 value) {
    if (DBG >= 2)
        fprintf(stderr, "[DEBUG] MWrite32 %08X -> %08X\n", value, addr);
    if (addr < vm.memory_size) {
        *(u32 *)&vm.memory[addr] = value;
    }
}

static void dmem_peek32(u32 addr, u32 *result) {
    if (addr < vm.memory_size) {
        *result = *(u32 *)&vm.memory[addr];
    }
    else {
        *result = 0;
    }
    if (DBG >= 2)
        fprintf(stderr, "[DEBUG] MRead32 %08X -> %08X\n", addr, *result);
}

static Dev dmem_device = {
    dmem_poke8,
    dmem_peek8,
    dmem_poke32,
    dmem_peek32,
    0x00000000,
    0x00000000,
    0xFFFFFFFF,
    1
};

static void uart_poke8(u32 addr, u8 value) {
    if (addr == 0) {
        putchar(value);
        fflush(stdout);
    }
}

static void uart_peek8(u32 addr, u8 *result) {
    if (addr == 0) {
        fflush(stdin);
        *result = getchar();
    }
}

#define FILES_CAPACITY 128

typedef struct {
    int used;
    FILE *fptr;
    u32 size;
} File;

static File opened_files[FILES_CAPACITY] = {0};

static int _drive_cbus = 0; // CPU-writable bus
static int _drive_dbus = 0; // Device-writable bus

static int drive_allocate_fd() {
    for (int i = 0; i < FILES_CAPACITY; ++i) {
        if (!opened_files[i].used) return i;
    }
    panic("All file descriptors are taken :-(", 0);
}

// Techinically it should be called a "file" device.
static void drive_poke32(u32 addr, u32 value) {
    if (addr == 0) {
        // WARNING: Duplicated code. Keep out.
        FILE *fptr = fopen((char *)&vm.memory[value], "rb");
        int fd = drive_allocate_fd();
        opened_files[fd].used = 1;
        opened_files[fd].fptr = fptr;
        fseek(opened_files[fd].fptr, 0, SEEK_END);
        opened_files[fd].size = ftell(opened_files[fd].fptr);
        fseek(opened_files[fd].fptr, 0, SEEK_SET);
        if (opened_files[fd].size >= 0x100000000ull) {
            fault("Tried to open file with size >=4GiB: %s\n", vm.memory[value]);
        }
        _drive_dbus = fd;
    }
    else if (addr == 4) {
        int fd = drive_allocate_fd();
        opened_files[fd].used = 1;
        opened_files[fd].fptr = fopen((char *)&vm.memory[value], "wb");
        fseek(opened_files[fd].fptr, 0, SEEK_END);
        opened_files[fd].size = ftell(opened_files[fd].fptr);
        fseek(opened_files[fd].fptr, 0, SEEK_SET);
        _drive_dbus = fd;
    }
    else if (addr == 8) {
        if (value > FILES_CAPACITY || !opened_files[value].used) {
            _drive_dbus = 0xFFFFF001;
            return;
        }
        _drive_dbus = 0;
        fclose(opened_files[value].fptr);
        opened_files[value].used = 0;
    }
    else if (addr == 12) {
        _drive_cbus = value;
    }
    else if (addr == 16) {
        if (value > FILES_CAPACITY || !opened_files[value].used) {
            _drive_dbus = 0xFFFFF001;
            return;
        }
        u8 buf;
        size_t c = fread(&buf, 1, 1, opened_files[value].fptr);
        _drive_dbus = c == 1 ? buf : 0xFFFFF000;
    }
    else if (addr == 20) {
        if (value > FILES_CAPACITY || !opened_files[value].used) {
            _drive_dbus = 0xFFFFF001;
            return;
        }
        u8 buf = value;
        size_t c = fwrite(&buf, 1, 1, opened_files[value].fptr);
        _drive_dbus = c == 1 ? buf : 0xFFFFF000;
    }
    else if (addr == 24) {
        if (value > FILES_CAPACITY || !opened_files[value].used) {
            _drive_dbus = 0xFFFFF001;
            return;
        }
        _drive_dbus = opened_files[value].size;
    }
    else if (addr == 28) {
        if (value > FILES_CAPACITY || !opened_files[value].used) {
            _drive_dbus = 0xFFFFF001;
            return;
        }
        fseek(opened_files[value].fptr, _drive_cbus, SEEK_SET);
        _drive_cbus = 0;
    }
}

static void drive_peek32(u32 addr, u32 *result) {
    if (addr == 12) {
        *result = _drive_dbus;
        _drive_dbus = 0;
    }
}

extern bool is_screen_initialized;
extern SDL_Renderer *screen_ren;
extern SDL_Window *screen_win;
extern SDL_Texture *screen_tex;
extern uint32_t screen_buf[WIDTH * HEIGHT];

#define SDL_WRAP(msg, ...) do { \
    if ((__VA_ARGS__)) {\
        fprintf(stderr, msg, SDL_GetError());\
        exit(1); \
    }} while(0)

#define RAMFB_BASE 24

void process_sdl_events();

static void scr_poke32(u32 addr, u32 value) {
    if (addr == 0 && !is_screen_initialized) {
        SDL_WRAP("Failed to initialize SDL: %s\n", SDL_Init(SDL_INIT_VIDEO) < 0);
        screen_win = SDL_CreateWindow("UCES Emulator", WIDTH, HEIGHT, 0);
        SDL_WRAP("Failed to open %d x %d window: %s\n", WIDTH, HEIGHT, !screen_win);

        screen_ren = SDL_CreateRenderer(screen_win, NULL);

        SDL_WRAP("Failed to create renderer: %s\n", !screen_ren);

        screen_tex = SDL_CreateTexture(screen_ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, WIDTH, HEIGHT);

        SDL_WRAP("Failed to create texture: %s\n", !screen_tex);
        is_screen_initialized = true;
    }
    else if (addr == 4) {
        SDL_SetRenderDrawColor(screen_ren, 0, 0, 0, 255);
        SDL_RenderClear(screen_ren);
        SDL_Rect rect = (SDL_Rect) {0, 0, WIDTH, HEIGHT};
        SDL_UpdateTexture(screen_tex, &rect, screen_buf, WIDTH * 4);
        SDL_RenderTexture(screen_ren, screen_tex, NULL, NULL);
        SDL_RenderPresent(screen_ren);
        process_sdl_events();
    }
    else if (addr < RAMFB_BASE) {
    }
    else if (addr <= RAMFB_BASE + sizeof(screen_buf)) {
        screen_buf[(addr - RAMFB_BASE) / 4] = swap_bytes32(value) | 0x000000FF;
    }
}

static void scr_peek32(u32 addr, u32 *result) {
    float mousex, mousey;
    SDL_MouseButtonFlags mousebtn;
    if (addr == 8) {
        mousebtn = SDL_GetMouseState(&mousex, NULL);
        *result = mousex;
    }
    else if (addr == 12) {
        mousebtn = SDL_GetMouseState(NULL, &mousey);
        *result = mousey;
    }
    else if (addr == 16) {
        mousebtn = SDL_GetMouseState(NULL, NULL);
        u32 flags = 0;
        if (mousebtn & SDL_BUTTON_LMASK) flags |= 1;
        if (mousebtn & SDL_BUTTON_MMASK) flags |= 2;
        if (mousebtn & SDL_BUTTON_RMASK) flags |= 4;
        *result = flags;
    }
    else if (addr < RAMFB_BASE) {
        *result = 0;
    }
    else if (addr <= RAMFB_BASE + sizeof(screen_buf)) {
        *result = swap_bytes32(screen_buf[(addr - RAMFB_BASE) / 4]) & 0xFFFFFF;
    }
}

static Dev uart_device = {
    uart_poke8,
    uart_peek8,
    NULL, NULL,
    0x1F822D0C,
    0x7FE00000,
    0x7FE0000F,
    1
};

static Dev drive_device = {
    NULL, NULL,
    drive_poke32,
    drive_peek32,
    0xE2DECD6B,
    0x7FE00010,
    0x7FE00030,
    1
};

static Dev scr_device = {
    NULL, NULL,
    scr_poke32,
    scr_peek32,
    0x158BF2AD,
    0x7FE00040,
    0x80184048, // Depends on WIDTH & HEIGHT
    1
};

Dev *devices[] = {
    &uart_device,
    &drive_device,
    &scr_device,
    &dmem_device
};

int init_dev() {
    return 0;
}
