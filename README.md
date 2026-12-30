# Gen2600

Gen2600 is an Atari 2600 emulator for Windows written in C++ and SDL2.

![Gen2600 Running Pitfall](https://github.com/RodX2010/Gen2600/blob/master/Screenshot.png)

## Usage

For Using Gen2600, simply launch the executable (Gen2600.exe). Once launched, it will open a 
Windows Explorer window for selecting a ROM, simply select a ROM, but notice not all games
might run (e.g. PAL games).

## Controllers

Gen2600, supports keyboard and controllers with the following key map:

| 2600   | Keyboard (P1) |
|--------|---------------|
| Stick  |   Arrow keys  |	
| Fire   |   Space       |	 

| 2600   | Keyboard (P2) |
|--------|---------------|
| Stick  |   WASD        |
| Fire   |   Left Shift  |


| 2600   | Controller           |
|--------|----------------------|
| Stick  |   D-Pad      		    |
| Fire   |   A (Xbox)           |


## How to compile

For compiling, follow these steps:
1. Install Visual Studio 2026 
2. Install the "Desktop development with C++" package via Visual Studio Installer
3. Simply clone the repo and compile.

## Current limitations 

- No PAL support.

## AI Disclaimer

- AI assistance was used for CPU instructions (inherited from GenNES) and some parts of TIA (Television Interface Adaptor).

## Legal information

No games are included. Use ROMs you are legally entitled to use. This project is not affiliated with or endorsed by Atari.
