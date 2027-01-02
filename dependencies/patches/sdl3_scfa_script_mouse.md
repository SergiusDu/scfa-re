# SDL scripted mouse state

The [pinned SDL release](../../cmake/settings/tools.cmake) keeps state for each mouse input source in `src/events/SDL_mouse.c`. The game's scripted presses need a distinct source and must confirm ownership before releasing a button. SDL may otherwise take the release from a physical device. The input fixtures also count capture requests through the dummy video driver's callback.

The patch exports source selection, per-source button state and callback replacement from the static library using SDL scalar types. The game and fixtures use these operations on the SDL thread. SDL retains sole ownership of the private mouse layout. The [scripted input decisions](../../docs/development/SCRIPTED_INPUT.md#decisions) link the pointer and capture tests.
