#include <SDL.h>
#include <cstdio>
#include <fstream>
#include <vector>
#include <cstdint>

#include "Bus.h"
#include "Cpu.h"

bool isLogoValid(const std::vector<uint8_t>& rom);
bool isHeaderChecksumValid(const std::vector<uint8_t>& rom);
void renderFrame (SDL_Renderer* renderer, SDL_Texture* texture, const FrameBuffer& frame);

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "Usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }

    std::ifstream romFile(argv[1], std::ios::binary);
    if (!romFile) {
        std::fprintf(stderr, "Failed to open ROM: %s\n", argv[1]);
        return 1;
    }

    std::vector<uint8_t> rom;
    char byte;
    while (romFile.get(byte)) {
        rom.push_back(static_cast<uint8_t>(byte));
    }

    if (rom.size() < 0x150) {
        std::printf("ROM size is too small to contain a Game Boy header\n");
        return 1;
    }

    std::printf("ROM size: %zu bytes\n", rom.size());
    std::printf(
        "Entry point: %02X, %02X, %02X, %02X\n",
        rom[0x100],
        rom[0x101],
        rom[0x102],
        rom[0x103]
    );
    std::printf("Title: ");
    for (std::size_t i = 0x0134; i <= 0x0143; i++){
        if (rom[i] == 0) break;
        std::printf("%c", rom[i]);
    }
    std::printf("\n");
    std::printf("Cartridge type: 0x%02X\n", rom[0x0147]);
    std::printf("ROM size code: 0x%02X\n", rom[0x0148]);
    std::printf("RAM size code: 0x%02X\n", rom[0x0149]);

    if (!isLogoValid(rom)) {
        std::fprintf(stderr, "Invalid Nintendo logo\n");
        return 1;
    }
    if (!isHeaderChecksumValid(rom)) {
        std::fprintf(stderr, "Invalid header checksum\n");
        return 1;
    }

    Bus bus(rom);
    Cpu cpu(bus);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::printf("SDL_Init error: %s\n", SDL_GetError());
        return 1;
    }

    const auto& frame = bus.getFrameBuffer();
    const int height = static_cast<int>(frame.size());
    const int width = static_cast<int>(frame[0].size());
    constexpr int scale = 4;
    
    SDL_Window* window = SDL_CreateWindow(
        "Game Boy Emulator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width * scale,
        height * scale,
        0
    );

    if (window == nullptr) {
        std::printf("SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    
    SDL_Renderer* renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED
    );

    if (renderer == nullptr) {
        std::printf("SDL_CreateRenderer error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_Texture* texture = SDL_CreateTexture(
        renderer, 
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        width,
        height
    );

    if (texture == nullptr) {
        std::printf("SDL_CreateTexture error: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }


    bool running = true;
    bus.write(0xFF47, 0x1B);
    while (running) {
        renderFrame(renderer, texture, frame);
        bus.tick(456);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_SPACE &&
                event.key.repeat == 0) {
                if (bus.read(0xFF47) != 0x1B) bus.write(0xFF47, 0x1B);
                else bus.write(0xFF47, 0xE4);
            }
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }
        SDL_Delay(10);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

bool isLogoValid(const std::vector<uint8_t>& rom) {
    const uint8_t nintendoLogo[] = {
        0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B,
        0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
        0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E,
        0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
        0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC,
        0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E
    };

    for (std::size_t i = 0; i < sizeof(nintendoLogo); i++){
        if (rom[0x0104 + i] != nintendoLogo[i]) return false;
    }
    return true;
}
bool isHeaderChecksumValid(const std::vector<uint8_t>& rom) {
    uint8_t checksum = 0;
    for (std::size_t i = 0x0134; i <= 0x014C; i++) {
        checksum = checksum - rom[i] - 1;
    }
    return checksum == rom[0x014D];
}

void renderFrame (SDL_Renderer* renderer, SDL_Texture* texture, const FrameBuffer& frame) {
    constexpr Uint32 palette [] = {
        0xFFFFFFFF, 0xFFAAAAAA, 0xFF555555, 0xFF000000
    };

    void* pixels = nullptr;
    int pitch = 0;

    if (SDL_LockTexture(texture, nullptr, &pixels, &pitch) != 0) {
        SDL_Log("SDL_LockTexture: %s", SDL_GetError());
        return;
    }

    auto* bytes = static_cast<Uint8*>(pixels);
    for (std::size_t y = 0; y < frame.size(); ++y) {
        auto* row = reinterpret_cast<Uint32*>(bytes + y * pitch);
        
        for (std::size_t x = 0; x < frame[y].size(); ++x) {
            row[x] = palette[frame[y][x]];
        }
    }
    SDL_UnlockTexture(texture);
    if (SDL_RenderClear(renderer) != 0 || SDL_RenderCopy(renderer, texture, nullptr, nullptr) != 0 ) {
        SDL_Log("Rendering failed: %s", SDL_GetError());
        return;
    }
    SDL_RenderPresent(renderer);
    
}