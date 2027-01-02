// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

/**
 * Runs the static initializers of a program for Windows in the order of the link, as every other system does. The start code
 * of the system layer, mingw-w64, calls __main for them, and its own one goes through their list from the last to the first.
 * This one takes its place in every program: it stands before the layer's library in each link.
 *
 * The list, __CTOR_LIST__, is made by the linker of the sections .ctors in the order of the link, and behind them those with a
 * priority, .ctors.<65535 - priority>, sorted by name. So the smallest priority is the last entry.
 *
 * GUARDED(sim-parity): the engine registers its types, Lua functions and serializers in static initializers.
 *   Why: in another order the simulation numbers and finds them differently than on the other systems.
 *   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/startup/initializers-in-link-order/ runs on every system.
 *   To change it: compare what scfa_registration_dump_sim prints with that of another system.
 */
typedef void (*Initializer)(void);

extern Initializer __CTOR_LIST__[]; // begins with an entry that is none, and ends with a null
extern Initializer __DTOR_LIST__[];

int atexit(void (*function)(void));

void __main(void);

/** Stands in the list itself, right behind the plain ones: the last priority there is. Only its address is used. An
 * initializer that does nothing cannot do this, as the compiler leaves its entry out. */
__attribute__((section(".ctors.00001"), used)) static Initializer plainInitializersEnd = &__main;

/** <entry>, of which the compiler no longer knows where it came from: to it the list and the marker are two variables, and it
 * may take for granted that a walk through one never arrives at the other. */
static Initializer* InTheList(Initializer* entry)
{
  __asm__("" : "+r"(entry));
  return entry;
}

void __do_global_dtors(void)
{
  static Initializer* next = &__DTOR_LIST__[1];
  while (*next != 0) {
    const Initializer run = *next;
    ++next;
    run();
  }
}

void __do_global_ctors(void)
{
  Initializer* const plainEnd = InTheList(&plainInitializersEnd);
  Initializer* last = plainEnd;
  while (last[1] != 0) {
    ++last;
  }
  for (; last != plainEnd; --last) {
    (*last)();
  }
  for (Initializer* each = InTheList(&__CTOR_LIST__[1]); each != plainEnd; ++each) {
    (*each)();
  }
  (void)atexit(&__do_global_dtors);
}

void __main(void)
{
  static int started = 0;
  if (started == 0) {
    started = 1;
    __do_global_ctors();
  }
}
