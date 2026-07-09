#pragma once

// Режим гри, обирається в GameSetup.
enum class GameMode {
    CoinsTime,   // основний: набір монет за обмежений час
    FishCount,   // до вилову заданої кількості риби
    Infinite     // без обмежень
};
