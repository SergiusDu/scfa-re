# Performance panel

Shows how fast the game runs, what it uses of your computer and what holds it back. It is drawn and measured by the engine; nothing of it reaches the simulation, so every player may use it in every game.

With the Remastered UI look, the score panel shows the frame rate all the time, at the right end of the line with the map's name. It is the same number as **FPS** here, and a click on it opens and closes this panel.

**To open and close it:** `/`, on the number pad or beside the right Shift. Shift+F11 shows the large window on the tab last chosen (Overview the first time), expands the small panel to it, or closes the large window. On a touch screen: **Keys** > **Speed and load**. In the console: `ren_PerformancePanel`.

It opens small, with the numbers alone. The arrow in its corner expands it to show tabs, bars and a graph or folds it again. The cross closes either view. Only the tabs, the dots, the arrow, the cross, **Record** (or **Stop**) and **Copy path** take the mouse. A click anywhere else on the panel reaches the game under it.

A click begun on one of those keys stays that click to its release: if the panel closes, or the game window loses focus, before the release, the key does not fire, the release is not given to the game under the panel, and a new press anywhere is a new click. Changing the panel's size while a click is held — the arrow, `ren_PerformancePanelLarge` in the console, or Shift+F11 expanding it — ends the click the same way: it does not fire, and its release is still the panel's. After the panel is reopened, its keys take the mouse once the reopened panel has been drawn.

**To move it:** drag it by the dots beside the arrow. It stays on the screen, and the game remembers its place, also after a restart and in another resolution. Closing the panel or losing focus ends a drag at once; the place it had already reached is the one remembered, and it is also saved when the game exits normally after such a drag. **To put it back:** double-click the dots, or `ren_PerformancePanelReset` in the console.

| Tab | What it answers |
|---|---|
| **Overview** | does the game run well, and what holds it back |
| **Graphics** | how even the frames are, and what the graphics card has to draw |
| **CPU** | where the time of a frame goes |
| **Simulation** | does the game's world keep its speed, and which player's computer is the slowest |
| **Network** | is the link good, and whose is the worst |

In the console: `ren_PerformancePanelLarge`, `ren_PerformancePanelTab` and `ren_PerformancePanelReset`.

The panel speaks the language that the game is set to. This page and the JSON of `ren_PerformanceDump` use the English words. All words stand in `src/moho/render/PerformanceWords.cpp`, each beside its English.

## When the game stutters

The panel shows that a frame took long, the game log can say why. On Windows:

1. Turn on **Options > Video > Log the cause of stutter**, also during a game.
2. Play until it has stuttered for a while.
3. Turn it off again, as it costs a little speed.
4. Send the log with **Report a bug** in the launcher.

The log then lists the functions of the game that the processor was in during the frames longer than 25 ms, for the longest one and every 30 seconds for all of them. In the console: `dbg_FrameSampler 25`, and `dbg_FrameSampler 0`.

## For scripts and agents

During a game, `ren_PerformanceDump <file>` writes one JSON reading. Relative paths start at the game's working
directory, as with `ren_InfoDump`. With the panel closed, the command collects ten seconds of frame, simulation and
network history. If the panel already has that history for this game, the next frame supplies the reading. A new
request replaces the file name of any request still collecting. If the game ends first, the request is canceled.
The console and the game log report the full path on success or the reason the dump failed.

Add these lines to a `/testinput` script after the game has started:

```text
con ren_PerformanceDump out.json
waitlog ren_PerformanceDump: wrote
```

`tabs` contains the display rows for Overview, Graphics, CPU, Simulation and Network, including their states and
graph columns. `raw` contains the underlying measurements, including frame timings, hardware use, simulation and
network history. Both use numbered player labels in place of player names.

<a id="performance-recordings"></a>

## Performance recordings

A recording keeps the readings behind all five tabs in one file so you can examine a match or a replay afterwards.
Recordings work in local and online matches. Each client writes its own file on its own computer.

Press **Record** at the bottom of the small panel or the large window. The button changes to **Stop**, and the
panel shows whether the recording is running, stopping, saved or has failed. **Copy path** copies the file path
shown beside it. Recording continues across tab changes and while the panel is closed. It ends when you press
**Stop**, when the match you are recording ends or when the game exits normally.

In the console, `ren_PerformanceRecord 1` starts recording and `ren_PerformanceRecord 0` stops it; with no
argument it reports the state. The console and the game log report the start, the saved file's full path, and any
refusal or failure. The panel button always starts at the full rate; the share of full readings is chosen only
when starting, in the console: `ren_PerformanceRecord 1 25` takes a full reading at 25 % of the scheduled samples.
The default, 100 %, takes one at each scheduled sample, twice a second. The percentage is a whole number from 1
to 100; other values are refused. The first scheduled sample always carries a full reading, as does the final
sample of a planned stop.

Files go in `performance-recordings` beside the game log. Without a log path from the launcher, they go in
`logs/performance-recordings` under the game's working folder. Each new file has a unique name that starts with
`Performance-` and ends with `.scfaperf`.

The [FlatBuffers format](../../src/moho/telemetry/PerformanceRecording.fbs) contains a header, one record per sample
and an end record when the recording finishes properly. The header includes the engine commit and build identity,
whether the build had uncommitted changes, the reported graphics adapter and driver, the number of logical processors,
the game data version and the sampling percentage.

Each sample includes its sequence number, elapsed recording time and the game tick and version when available. In a
replay it also includes the segment. The readings preserve the reasons for unavailable measurements under `unavailable`.
Player names appear as numbered labels such as `player 1`.

The replay reference can contain a local replay's full path or an online game ID. Check the local path for private
folder names before sharing a recording or its decoded output.

For a match played on this computer, the recording also names a companion replay: the sealed replay is published
once, when the match closes, beside the performance recording, under a name made from the first recording's file
name. Every recording of that match in the same folder names the same companion, even one stopped before the match
ends; the game's ordinary replay path may be replaced by the next match, so it alone does not identify this match.
The name is fixed when recording starts and only plans the file: the reader's summary reports it beside the stored
replay reference as `companion`, or `null` when no name is stored. `companion.file` is `found` when a regular file
has that name beside the recording (its content is not checked, so it is possible, not proven, to be this match's
replay), `notFound` when none is there (the match may still be open, the game may have ended before the match
closed, or the file was moved), `notAFile` when something else has the name, `cannotCheck` with the system error,
and `invalidName` when the stored name is not a plain file name. Moving the recording and its companion together
keeps `found`. A companion replay is an ordinary replay file: like the game's own replay, it is not anonymised, so
check it before sharing it, just as you check the recording.

After the game process stops unexpectedly, you can still read the complete records that the writer flushed. Samples
still waiting to be written are lost. The reader reports `partial-tail` for a record cut short, `interrupted` for a
recording without a clean end and `complete` for a clean recording.

### Reading a recording

Run it from a source checkout of the engine; on first use it builds the reader there with the local C++
toolchain.

```sh
scfa telemetry "<path from Copy path>" --from-tick 900 --to-tick 1100
```

This prints the header, the matching samples and a summary as JSON Lines on standard output. With tick or
sequence filters and no `--peaks` or `--camera-bin`, the first 20 matching samples are printed; the summary
counts every sample in the file and every match either way, so its `matched` and `emitted` counts show
how many the range holds and how many were printed. `--limit COUNT` prints up to COUNT matching samples
instead; `--limit 0`, the default with `--peaks` or `--camera-bin` or with no filters, prints none. For
every option, see [the telemetry entry](../reference/COMMAND-REFERENCE.md#telemetry) in the command reference.

Recordings from the earlier preview trees end in `.jsonl`, one JSON object per line; the game no longer writes
them, but the same command still reads them: it tells the kinds apart by the file's first bytes, not by the
extension. `--peaks` reads the sample metrics of both kinds over every matching sample; a measured zero counts
as a reading there, and only a missing or null number counts as unavailable. Its input-latency
extremes, `--camera-bin`, `--frame-stages` and `--input-id` need the preview traces, which a current
`.scfaperf` file does not hold: there `--input-id` matches nothing, `--frame-stages` finds no stages and
every matching window counts as unavailable for the camera bins.

## What each word means

Each row reads the same way: what the game reaches, and behind the slash what it could be.

| Word | What it counts | Good to know |
|---|---|---|
| **FPS** | frames that the game made in the last second; behind the slash the frame rate limit, if there is one | the higher, the smoother |
| **1% low** | the frame rate that 99 of 100 frames reach, over the last 10 seconds | far below FPS: the game stutters now and then |
| **Displayed FPS** | frames of the last second that reached the screen | lower than FPS: some frames were made for nothing |
| **Sim speed** | how much of the speed that the players have set the game's world reaches: 100 % is as asked. Behind it the speed itself and the one that is set; 1.0x is the normal speed. In a pause the last value stays, paler, and the row is called **Paused at**; after the game's end **Ended at** | below 100 %: a computer in the game cannot keep up, and everybody waits for it |
| **CPU** | how busy all programs together keep the whole processor; then how many cores' worth of it is the game's. Where the system does not tell the whole load (Android): the game's share of all cores | seldom near 100 %: one part of the game's work has to be done by one core, and that is a small share of a processor with many. The tab CPU tells the game and the other programs apart |
| **GPU** | the share of the time from the first command of each frame to its end on the graphics card, short waits for the processor in between included; then its time for one frame, and how long a frame lasts | near 100 %: the card is at its limit |
| **RAM** | main memory that the game uses, and what the computer has | the number that Task Manager and Activity Monitor show |
| **VRAM** | graphics memory that the game uses, and what the driver lets it use | on Apple computers and on graphics chips inside the processor this is a part of the RAM |
| **Limited by** | what holds the game back now; on the tab Simulation what keeps the game's world from running faster | see below |
| **Reason** | the number that shows it | |
| **Without it** | how fast the game could go if that did not hold it back, and what would stop it there | an estimate; left out when no number tells |

**Graphics**

| Word | What it counts | Good to know |
|---|---|---|
| **Frame time** | the longest frame of each tenth of a second, over the last 10 seconds, the newest at the right; the number is the longest of all | the line across is the frame that the limit asks for; a peak above it is a stutter |
| **Resolution** | the size of the picture in pixels | |
| **3D resolution** | the size at which the game's world is drawn, and its share of the picture's width and height | below 100 %: drawn smaller and enlarged, which spares the graphics card; above: drawn larger and shrunk, which costs it time and memory |
| **Draw calls** | orders to the graphics card for one frame | many of them cost the processor time |
| **Triangles** | what those orders draw | many of them cost the graphics card time |
| **Renderer** | the graphics interface in use | |
| **Vertical sync** | whether frames wait for the display | |

**CPU**

| Word | What it counts | Good to know |
|---|---|---|
| **This game** | the game's share of all processor cores, and the same in whole cores | |
| **Other programs** | what all other programs and the system take of them | red: they fill the processor, so closing some of them helps |
| the kinds of cores, such as Super, Performance and Efficiency | one small bar for each core: how busy all programs together keep it. The fastest kind stands first, with the name that the system gives it | yellow: this core is full. No system tells which program filled which core |
| **Filled by** | who has reached the processor's limit: other programs, the game on all cores, or the game on one thread | one thread: more cores do not help, faster ones do |
| **Longest** | the longest frame of the last 10 seconds; on the tab Simulation the longest tick | |
| **Work, longest** | the longest work of the game's main thread in each tenth of a second, over the last 10 seconds | red while a frame rate limit is set: this computer's processor cannot hold the limit |
| **Work** | the part of a frame in which the game's main thread works | the four parts together are the whole frame |
| **Wait for limit** | the part in which it waits because of the frame rate limit | |
| **Wait for display** | the part in which it waits for the display | |
| **Wait for GPU** | the part in which it waits for the graphics card | |

**Simulation**

| Word | What it counts | Good to know |
|---|---|---|
| **Tick** | the time of one step of the game's world, ten of which make a second of the game; behind the slash the time that a step may take at the speed that the players have set | above it: this computer cannot keep up |
| **Last 10 s** | the first graph: the speed against the speed that the players have set, twice a second. The second: the longest tick of each tenth of a second against the time that it may take | the speed sags and the ticks do not: another player's computer is the slow one |
| a player's name | the speed that this player's computer can hold (10.0x stands for that and more), the slowest first, at most eight | the first one holds the game back when it is below the speed set |

**Network**

| Word | What it counts | Good to know |
|---|---|---|
| **Connection** | whether the players are linked to each other, or all to a server | |
| **Ping** | the time that a packet takes to the server and back; behind it how much that time changes from one packet to the next (jitter) | a steady 100 ms plays better than one that jumps between 40 and 100 |
| **Longest ping** | the same to the player with the worst link | |
| **Last 10 s** | the first graph: the ping. The second: the steps in hand; a full red column is a moment in which the game stood still and waited | |
| **Packet loss** | the share of the packets that never came | what is lost is sent again, and that takes time |
| **Largest loss** | the same on the worst link of all players | |
| **Packets** | how many come in, and behind it go out, each second | |
| **Resends** | packets sent again because no answer came; behind it those sent twice on purpose while a link is bad | many: a player's line loses packets |
| **Data** | what the server sends you each second | |
| **Steps in hand** | steps of the game that this computer may compute at once, because the orders of all players are here. In a game on a server: steps between the newest one that came and the one on your screen, and how many the game wants to keep | none left: the next late packet stops the game |
| **Waits** | how often the game had to wait for somebody since the panel was opened, and for how long in all; during a wait for whom | |
| a player's name | the ping to this player, the worst first, at most eight; behind it the packets lost, and "relay" when the packets go by way of a relay server, or "Steam" when they go over Steam. The line under it: how many steps that computer is behind yours, and the packets sent to it again | the colour is that of the worse of ping and loss |

Only in a game on a server:

| Word | What it counts | Good to know |
|---|---|---|
| **Reconnects** | how often the link to the server was made anew | |
| **Late steps** | steps that came later than they were to be shown; behind it how late nearly all of them are at most | the game then keeps more steps in hand |
| **Guessed steps** | steps that your screen showed by guessing on, as the true one was not here yet | units may jump a little when it comes |
| **Missing steps** | steps that were not here when their turn came, and how long the picture stood still for them | |
| **Catch-ups** | how often the game ran faster for a moment to make up for a wait | |
| **Prediction** | whether your own units move at once, before the server has answered | |
| **Corrections** | how often the server's answer was another one than that guess, and by how much, in units of the map | |
| the last rows | what the server's data is made of, and the share of each part | |

Ping is green below 150 ms, yellow below 300 ms, else red. Loss is green below 1 %, yellow below 3 %, else red.

A number that your system does not tell is left out. Android does not tell what other programs do. All are the game's own, not those of the whole computer.

| Colour | FPS and Sim speed | RAM and VRAM |
|---|---|---|
| green | at the target | |
| yellow | below 95 % of it | 90 % full |
| red | below 80 % of it | 95 % full |

In a graph each column has the colour of its own moment:

| Colour | Frame time | Work and Tick | Speed |
|---|---|---|---|
| green | as the limit asks | below 80 % of what it may take | at the target |
| yellow | a quarter longer | 80 % of it | below 95 % of it |
| red | twice as long: a frame is missing | all of it and more | below 80 % of it |

Without a frame rate limit a frame is held against the usual one of these ten seconds.

The frame, the lines and the bars have the colours of your faction. Green, yellow and red always mean the state.

On a small screen the bars are left out, then what stands behind the slash.

## Limited by

**The picture**

| It says | Reason, for example | What helps |
|---|---|---|
| **Frame rate limit** | Set to 100 FPS | nothing needed; or a higher limit in Options > Video |
| **Vertical sync** | Waiting 8.0 of 16.7 ms | nothing needed |
| **The display** | Waiting 8.0 of 16.7 ms | the same without vertical sync: the display has no room yet for another picture; nothing needed |
| **GPU** | Busy 9.8 of 10.0 ms | a lower 3D resolution, fewer effects |
| **Unknown** | Vulkan and Direct3D 12 tell it | Direct3D 9 and 11 do not say how long the game waits; the other numbers are right there too |
| **CPU, main thread** | Busy 9.0 of 10.0 ms, or: Other programs use all cores | fewer units on the screen, a smaller interface; or closing other programs. A better graphics card does not help |

**Without it** answers: is it worth it to raise the limit, or to buy a faster graphics card? "About 200 FPS (GPU)" says that the game would go up to about 200 frames per second, and that the graphics card would stop it there. It is an estimate: a card with little to do runs slower to save power, so it may do more.

**The simulation**

Every computer in a game computes the same world, so the slowest one sets the speed for all.

| It says | Reason, for example |
|---|---|
| **Chosen game speed** | Set to 1.0x: the game runs as asked; "Without it" names the computer that would be too slow first |
| **This computer**, or a player's name | Reaches 0.8x at most |
| **This computer** | A step takes 120 ms, 100 are allowed |
| **Waits for** a player | Orders have not arrived: the network, or that computer is late |
| **Unknown** | none of these |

## How it is measured

| Rule | Why |
|---|---|
| A rate is what was counted divided by the time in which it was counted | a mean of rates, or a value smoothed twice, shows more frames than there were |
| All numbers change together, twice a second | they can be read, and belong to the same moment |
| Each number stands for one second, the 1% low for ten | long enough to be steady, short enough to follow the game |
| The 1% low is the 99th percentile of the frame times, written as a rate; it needs 100 frames | the same as in MangoHud and CapFrameX's "P1" |
| In a pause, what only a running game makes stands: its speed, the reason of that speed, its ticks and their graphs. Frames, processor, card, memory and pings go on | they would else fall to nothing, and their last values are what one pauses to read; they are counted on a clock that stands in a pause, so the graphs go on after it without a gap |
| Closed with no dump pending, the panel measures nothing | [the engine passes it with every frame](#what-the-closed-panel-costs) |

| Part | Where |
|---|---|
| Arithmetic and rows | [`PerformanceReading.cpp`](../../src/moho/render/PerformanceReading.cpp), held by [`PerformanceReadingTests.cpp`](../../tests/render/PerformanceReadingTests.cpp) |
| The Network tab's history | [`PerformanceNetwork.cpp`](../../src/moho/render/PerformanceNetwork.cpp), held by [`PerformanceNetworkTests.cpp`](../../tests/render/PerformanceNetworkTests.cpp) |
| What a closed panel costs | [`PerformanceHooks.h`](../../src/moho/render/PerformanceHooks.h), held by [`PerformanceHooksTests.cpp`](../../tests/render/PerformanceHooksTests.cpp) |
| Where it stands once it was moved | [`PerformancePlace.h`](../../src/moho/render/PerformancePlace.h), held by [`PerformancePlaceTests.cpp`](../../tests/render/PerformancePlaceTests.cpp) |
| The drag, its pending place, and the way back. `ren_PerformancePanelReset` may come from a script of the simulation, so it only asks: the window's thread puts the panel back and forgets its saved place, through the one operation beside the press and the one place owner, over the preferences adapter | [`PerformancePanelPlace.h`](../../src/moho/render/PerformancePanelPlace.h) (the owner, its snapshots and its writes), [`PerformancePointer.h`](../../src/moho/render/PerformancePointer.h) (the one operation for claiming and applying a reset, saving a pending place and applying a mouse message's place outcome), [`PerformancePanelPlace.cpp`](../../src/moho/render/PerformancePanelPlace.cpp) (the command that only asks, and the preferences adapter), held by [`PerformancePanelPlaceTests.cpp`](../../tests/core/PerformancePanelPlaceTests.cpp) (the owner, the real command and the adapter on a preferences file of its own) and [`PerformanceHooksTests.cpp`](../../tests/render/PerformanceHooksTests.cpp) (the frame sync, the shown mouse and the double click through that operation, with the store under a lock that says where each write ran) |
| Drawing | [`PerformancePanel.cpp`](../../src/moho/render/PerformancePanel.cpp) |
| What the renderers count | [`FrameCounters.h`](../../src/scfa/gal/FrameCounters.h) |
| What each system tells of processor time and memory | [`ProcessUsage.h`](../../src/platform/ProcessUsage.h) |

## What the closed panel costs

The engine meets the panel in six places: at the frame's sync, at the frame rate limit, at the frame's start, where a renderer waits for the display, at each mouse message and where the frame is drawn. Each is an inline check of a snapshot of the panel's state word in [`PerformanceHooks.h`](../../src/moho/render/PerformanceHooks.h) or of a counter in [`FrameCounters.h`](../../src/scfa/gal/FrameCounters.h); with the panel closed and no dump asked for, nothing behind it is called. The word holds shown and form together with a revision, so the console can open, close and resize the panel from any thread by turning the word alone, without waiting for the panel's lock; the panel embodies a newer revision at its next frame, mouse message, drawing or save. While closed, a mouse message decides over that word and the held press's token alone. The sync also looks whether `ren_PerformancePanelReset` was called; the next frame then puts the panel's place back, closed or open, and so does each save of the preferences at the end of the game.

Measured before this join, on the flag checks the state word replaces: all six together took 0.6 ns (200 million rounds, three times, against an empty function; Apple M4, the project's LLVM at `-O2`). At 100 frames per second that is less than a ten-millionth of the time. The look for a reset came later, on that same code: it adds less than the 0.2 ns by which two rounds differ (200 million rounds, six of nine that nothing else disturbed; an x64 computer, LLVM 22 at `-O2`). Neither reading measures the joined checks above.

One thing is there before the panel opens: on Vulkan the device is made with the extension that tells when a frame was displayed, where the driver has it, as an extension cannot be added later. No time is asked for until the panel opens.

[`PerformanceHooksTests.cpp`](../../tests/render/PerformanceHooksTests.cpp) holds this: it puts counters in the panel's place, and refuses engine code that includes the panel by another header.
