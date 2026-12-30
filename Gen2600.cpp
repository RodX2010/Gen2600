#include "./Atari2600/Atari2600.h"
#include <SDL.h>

UINT g_WindowWidth = 160;
UINT g_WindowHeight = 222;

inline std::wstring PickROM()
{
    wchar_t Path[MAX_PATH] = L"";

    OPENFILENAMEW Dialog{};
    Dialog.lStructSize = sizeof(Dialog);
    Dialog.lpstrFilter = L"All files (*.*)\0*.*\0";
    Dialog.lpstrFile = Path;
    Dialog.nMaxFile = MAX_PATH;
    Dialog.lpstrTitle = L"Select a ROM";
    Dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetOpenFileNameW(&Dialog))
        return L"";

    return Path;
}

int main(int argc, char *argv[])
{
    int Result = SDL_Init(SDL_INIT_EVERYTHING);
    if (Result)
    {
        std::cerr << "SDL_Init failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_Window *pWindow = SDL_CreateWindow("Gen2600", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,  768, 576, SDL_WINDOW_SHOWN);
    if (!pWindow)
    {
        std::cerr << "SDL_CreateWindow failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_Renderer *pRenderer = SDL_CreateRenderer(pWindow, -1, SDL_RENDERER_ACCELERATED);
    if (!pRenderer)
    {
        std::cerr << "SDL_CreateRenderer failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_RenderSetLogicalSize(pRenderer, 768, 576);
    SDL_Texture *pBackBuffer = SDL_CreateTexture(pRenderer, SDL_PIXELFORMAT_ARGB8888, 0, g_WindowWidth, g_WindowHeight);
    if (!pBackBuffer)
    {
        std::cerr << "SDL_CreateTexture failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    std::vector<UINT> FrameBuffer(g_WindowWidth * g_WindowHeight, 0xFF000000);
    SDL_UpdateTexture(pBackBuffer, nullptr, FrameBuffer.data(), g_WindowWidth * sizeof(UINT));

    std::wstring FilePath = PickROM();
    if (FilePath.empty())
        return 0;

    Atari2600 Atari2600;
    Atari2600.Load(FilePath);
    
    SDL_AudioSpec Spec{};
    Spec.freq = 31400;
    Spec.format = AUDIO_S16SYS;
    Spec.channels = 1;
    Spec.samples = 512;
    SDL_AudioDeviceID Audio = SDL_OpenAudioDevice(nullptr, 0, &Spec, nullptr, 0);
    SDL_PauseAudioDevice(Audio, 0);

    SDL_GameController* Pads[2]{};
    bool Running = true;
    while (Running)
    {
        SDL_Event Event{};
        while (SDL_PollEvent(&Event))
        {
            if (Event.type == SDL_QUIT)
                Running = false;
            if (Event.type == SDL_CONTROLLERDEVICEADDED)
            {
                for (auto& Pad : Pads)
                {
                    if (!Pad)
                    {
                        Pad = SDL_GameControllerOpen(Event.cdevice.which);
                        break;
                    }

                    SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(Event.cdevice.which));
                }
            }
            if (Event.type == SDL_CONTROLLERDEVICEREMOVED)
            {
                for (auto& Pad : Pads)
                {
                    if (Pad && Pad == SDL_GameControllerFromInstanceID(Event.cdevice.which))
                    {
                        SDL_GameControllerClose(Pad);
                        Pad = nullptr;
                    }
                }
            }
        }

        const Uint8* Keys = SDL_GetKeyboardState(nullptr);

        BYTE Joystick = 0xFF; // A 0 bit means pressed

        // Player 1
        if (Keys[SDL_SCANCODE_RIGHT]) Joystick &= ~0x80;
        if (Keys[SDL_SCANCODE_LEFT]) Joystick &= ~0x40;
        if (Keys[SDL_SCANCODE_DOWN]) Joystick &= ~0x20;
        if (Keys[SDL_SCANCODE_UP]) Joystick &= ~0x10;

        // Player 2
        if (Keys[SDL_SCANCODE_D]) Joystick &= ~0x08;
        if (Keys[SDL_SCANCODE_A]) Joystick &= ~0x04;
        if (Keys[SDL_SCANCODE_S]) Joystick &= ~0x02;
        if (Keys[SDL_SCANCODE_W]) Joystick &= ~0x01;

        // The switches are on the console and not on the controllers,
        // so we don't need two of each.
        BYTE Switches = 0x0B;
        if (Keys[SDL_SCANCODE_RETURN]) Switches &= ~0x01;
        if (Keys[SDL_SCANCODE_TAB]) Switches &= ~0x02;

        bool Fire[2] = {Keys[SDL_SCANCODE_SPACE], Keys[SDL_SCANCODE_LSHIFT]};
        for (UINT i = 0; i < 2; i++)
        {
            int Shift = i == 0 ? 4 : 0; // Player 2 uses the lower bits, while Player 1 uses the upper bits
            if (SDL_GameControllerGetButton(Pads[i], SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) Joystick &= ~(0x08 << Shift);
            if (SDL_GameControllerGetButton(Pads[i], SDL_CONTROLLER_BUTTON_DPAD_LEFT)) Joystick &= ~(0x04 << Shift);
            if (SDL_GameControllerGetButton(Pads[i], SDL_CONTROLLER_BUTTON_DPAD_DOWN)) Joystick &= ~(0x02 << Shift);
            if (SDL_GameControllerGetButton(Pads[i], SDL_CONTROLLER_BUTTON_DPAD_UP)) Joystick &= ~(0x01 << Shift);
            if (SDL_GameControllerGetButton(Pads[i], SDL_CONTROLLER_BUTTON_START))  Switches &= 0x01;
            if (SDL_GameControllerGetButton(Pads[i], SDL_CONTROLLER_BUTTON_BACK)) Switches &= 0x02;
            if (SDL_GameControllerGetButton(Pads[i], SDL_CONTROLLER_BUTTON_A)) Fire[i] = true;
        }

        Atari2600.SetInput(Joystick, Switches, Fire[0], Fire[1]);
        Atari2600.Run();

        auto& Samples = Atari2600.GetSamples();
        SDL_QueueAudio(Audio, Samples.data(), static_cast<UINT>(Samples.size() * sizeof(INT16)));
        Samples.clear();

        // Wait while more than about 3 frames are queued
        while (SDL_GetQueuedAudioSize(Audio) > 3200)
            SDL_Delay(1);

        SDL_UpdateTexture(pBackBuffer, nullptr, Atari2600.GetFrameBuffer(), g_WindowWidth * sizeof(UINT));
        SDL_RenderClear(pRenderer);

        SDL_Rect Source{8, 0, 152, static_cast<int>(g_WindowHeight)};
        SDL_RenderCopy(pRenderer, pBackBuffer, &Source, nullptr);
        SDL_RenderPresent(pRenderer);
    }

    SDL_DestroyRenderer(pRenderer);
    SDL_DestroyWindow(pWindow);
    SDL_DestroyTexture(pBackBuffer);
    
    return 0;
}
