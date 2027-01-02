// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the values of one performance reading, and nothing else.
// The panel's graphs, history and rows stay with the renderer (moho/render/PerformanceReading.h),
// which includes this header; the recorder includes it without the renderer.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "platform/ProcessorValues.h"

namespace moho::framerate
{
  /**
   * What keeps the frame rate from being higher.
   */
  enum class Limit : std::uint8_t
  {
    Unknown,
    FrameLimit, ///< the frame rate limit
    Display,    ///< vertical sync
    Gpu,        ///< the graphics card
    Cpu,        ///< the frame thread of the game
  };
} // namespace moho::framerate

namespace moho::perfpanel
{
  using framerate::Limit;

  /**
   * What the next step of the simulation waits for.
   */
  enum class Wait : std::uint8_t
  {
    Nothing,
    Readiness, ///< a player has not begun yet
    Data,      ///< a player's orders for it have not come
    Answer,    ///< a player has not said that ours have come
  };

  /**
   * Everything that is counted of the link at one moment. Counts go up from the game's start.
   */
  struct NetSample
  {
    double at = 0.0;        ///< seconds of a clock that only goes forward
    float pingMs = 0.0f;    ///< the longest one of all links; 0: none
    std::uint64_t sent = 0; ///< packets
    std::uint64_t received = 0;
    std::uint64_t resends = 0; ///< sent again because no answer came
    std::uint64_t copies = 0;  ///< sent twice on purpose while a link resends
    bool counted = true;       ///< false: the links are not ours (FAF's adapter), and nobody told the four above

    // ---- players linked to each other ----
    int step = 0;        ///< the last step of the simulation that has begun
    int ready = 0;       ///< steps in hand: the orders of all players are here
    int coming = 0;      ///< steps that some players' orders are missing for
    int queued = 0;      ///< steps of our own orders that have gone out
    bool paused = false; ///< a pause, on a server too, is no wait
    Wait wait = Wait::Nothing;
    std::string waitsFor{};

    // ---- a game on a server ----
    bool server = false;
    double depth = 0.0;        ///< steps between what the display shows and the newest that has come
    int target = 0;            ///< steps that it wants to stay behind
    std::uint64_t starved = 0; ///< how often it had nothing to show
    std::uint64_t bytes = 0;
    bool simulatedHere = false;
  };

  /**
   * What the samples of the last seconds add up to.
   */
  struct NetReading
  {
    /**
     * One tenth of a second.
     */
    struct Column
    {
      float pingMs = 0.0f; ///< 0: not known
      float steps = -1.0f; ///< in hand, or in the display's buffer; below 0: nothing was counted there
      bool waited = false;
      bool stepsObserved = false;
    };
    std::vector<Column> columns{}; ///< oldest first

    double jitterMs = 0.0; ///< how much the ping changes from one sample to the next, on the mean
    double receivedPerSecond = 0.0;
    double sentPerSecond = 0.0;
    double resendsPerSecond = 0.0;
    double copiesPerSecond = 0.0;
    double bytesPerSecond = 0.0;

    unsigned waits = 0; ///< since the panel was opened
    double waitedSeconds = 0.0;
    double waitsSince = 0.0; ///< seconds that the wait of now has lasted; 0: nothing is waited for
    std::string waitsFor{};
    NetSample last;
    bool jitterObserved = false;
    std::array<bool, 5> rateObserved{};
  };

  /**
   * One player of the game and the speed that this player's computer can hold.
   */
  struct Player
  {
    std::string name{};
    double speed = 1.0;
    bool here = false;         ///< it is the one at this computer
    double pingMs = -1.0;      ///< there and back; below 0: not known
    double lossPercent = -1.0; ///< of the packets from there; below 0: not known
    bool relayed = false;      ///< the packets go by way of a relay server
    bool steam = false;        ///< the link runs over Steam, relayed there or not
    int behind = 0;            ///< steps that this player's computer trails ours
    std::uint64_t resends = 0; ///< packets sent to it again, since the game's start
    bool linked = false;
  };

  /**
   * The link to the server that a game runs on.
   */
  struct ServerLink
  {
    double pingMs = -1.0;
    double lossPercent = -1.0;
    unsigned reconnects = 0;

    /**
     * What it sends is shown a few steps late, so that a late packet is no gap (net_ClientInterp).
     */
    std::uint64_t lateViews = 0;
    double late95Ms = 0.0;    ///< 95 of 100 come at most this late
    std::uint64_t madeUp = 0; ///< steps shown by guess
    std::uint64_t missing = 0;
    double waitedSeconds = 0.0;
    std::uint64_t catchUps = 0;

    /**
     * Our own units move before the server's answer comes (net_ClientPredict).
     */
    bool predicts = false;
    std::uint64_t corrections = 0;
    double correctionMean = 0.0; ///< in units of the map

    struct Lane
    {
      std::string name{};
      double bytesPerSecond = 0.0;
    };
    std::vector<Lane> lanes{};
    bool linkObserved = false;
    bool latenessObserved = false;
  };

  /**
   * One step of the simulation on this computer.
   */
  struct Tick
  {
    float age = 0.0f; ///< seconds since it ended
    float ms = 0.0f;
  };

  /**
   * What does not come from counting: read once for each change of the panel.
   */
  struct Scene
  {
    int width = 0; ///< of the picture, in pixels
    int height = 0;
    double worldShare = 1.0; ///< the 3D view's width and height as a share of the picture's
    std::uint32_t drawCalls = 0;
    std::uint64_t triangles = 0;
    bool drawsObserved = false; ///< while false the counts say nothing; when true a counted 0 stands
    std::string renderer{};
    bool vsync = false;
    std::vector<Tick> ticks{}; ///< of the last History::kLowSeconds, oldest first
    std::vector<Player> players{};
    NetReading net;
    std::vector<platform::processors::Kind> kinds{};
    std::optional<ServerLink> server{}; ///< empty: no server runs this game
  };

  /**
   * The numbers of the panel. An empty one is not known and is left out.
   */
  struct Reading
  {
    std::optional<double> fps{};
    std::optional<double> fpsLow{};
    std::optional<double> displayedFps{};
    std::optional<double> speed{};
    double speedTarget = 1.0;
    bool inGame = false;
    bool paused = false;
    bool over = false;
    std::optional<double> cpuShare{}; ///< 0 to 1 of all cores
    std::optional<double> cpuCores{};
    unsigned cores = 0;
    std::optional<double> othersShare{}; ///< 0 to 1 of all cores: what all other programs and the system take
    std::optional<double> allShare{};    ///< 0 to 1 of all cores: all programs together, this one too
    std::vector<std::optional<double>>
      processors{}; ///< 0 to 1 for each processor, all programs together; empty: no interval counted for it
    std::optional<double> gpuShare{}; ///< 0 to 1 of the time
    std::optional<double> gpuMs{};    ///< for one frame
    std::uint64_t memory = 0;
    std::uint64_t memoryTotal = 0;
    std::optional<std::uint64_t> videoMemory{};
    std::uint64_t videoMemoryTotal = 0;
    Limit limit = Limit::Unknown;
    double frameLimit = 0.0; ///< frames per second; 0: none

    // The parts of a frame, in milliseconds: the mean of the last second. Together they are the whole frame.
    std::optional<double> frameMs{};
    double workMs = 0.0;
    double limitWaitMs = 0.0;
    double displayWaitMs = 0.0;
    double cardWaitMs = 0.0;
    /**
     * Whether the renderer told its waits. Direct3D 9 and 11 do not: then the work is not known, and it is no limit.
     */
    bool waitsTold = true;
    double longestMs = 0.0; ///< of the last kLowSeconds
    std::vector<std::optional<float>>
      longest{}; ///< the longest frame of each of kColumns equal spans, oldest first; empty: no frame in the span
    std::vector<std::optional<float>> longestWork{}; ///< the same of the time in which the main thread worked
    double longestWorkMs = 0.0;
    std::vector<std::optional<float>> speeds{}; ///< the speed as a share of the speed set, one for each beat, oldest
                                                ///< first; empty: no pace counted for the beat
    Scene scene;
    bool usageObserved = false;
    bool usageIntervalObserved = false;
    bool frameInWindow = false; ///< a frame was counted in the longest columns' window, a longest of 0 included
  };
  inline constexpr std::size_t kColumns = 100;
} // namespace moho::perfpanel
