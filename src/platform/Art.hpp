// =============================================================================
//  platform/Art.hpp — procedural art: generated textures + character drawing.
//
//  Nothing here is loaded from an image file. Textures are painted pixel by
//  pixel (or shape by shape) at start-up, and the characters are drawn from
//  ellipses, circles and lines every frame. This keeps the APK tiny and the
//  art 100% original.
//
//  Characters are drawn in LOCAL coordinates with the feet at (0,0), then
//  placed with a transform (translate, flip for facing, squash/stretch).
// =============================================================================
#pragma once

#include "core/Vec2.hpp"
#include "platform/RaylibHandles.hpp"

#include <raylib.h>

#include <array>

namespace lumbra {

/// Which animal: the body is shared, the details on top differ.
enum class Species { Pangolin, Hare, Hedgehog, Bushbaby, Tortoise, CaneRat };

/// A face. The eyes are small, so feelings are drawn mostly with the brow
/// line, the eye shape and a small mouth under the snout.
enum class Expression { Neutral, Sad, Happy, Determined, Surprised };

/// Everything needed to draw Kato (or a friend) in one pose.
struct CritterPose {
    float facing = 1.0f;  ///< +1 right, -1 left
    float squashX = 1.0f; ///< squash & stretch (1 = neutral)
    float squashY = 1.0f;
    float runPhase = 0.0f;  ///< leg cycle (radians)
    float runAmount = 0.0f; ///< 0 standing … 1 full run
    bool airborne = false;
    float blink = 0.0f; ///< 1 = eyes shut
    float hug = 0.0f;   ///< 0..1 arms out for a hug
    float lean = 0.0f;  ///< radians, tilt into the run
    Color brush{};      ///< paint colour on Kato's brush tip (alpha 0 = no brush)
    Expression expression = Expression::Neutral;
};

/// Everyone Kato meets: Nakato (Kato's twin), three friends and their teacher.
/// Jjajja, Opio and Akello are villagers for levels that use 'C' tiles.
enum class Friend { Nakato, Mukisa, Apio, Wanjala, Okello, Jjajja, Opio, Akello };
Friend friendFromName(const char* name);

/// What a speech bubble shows. The village talks in pictures, not words.
enum class Bubble {
    Hello,     ///< a waving paw
    WantsFood, ///< a tuber: "are you carrying food?"
    Trade,     ///< tuber -> paint: "share food and I'll share paint"
    Thanks,    ///< a heart
    Listens,   ///< an ear and a small heart: "I am listening"
    Presses,   ///< a pointing hand and jagged marks: scolding, or "cheer up!"
    NeedFood,  ///< an empty basket: "not enough food yet"
};

struct UmbraPose {
    float scale = 1.0f;
    int mood = 0;               ///< 0 follow, 1 hunt, 2 eat, 3 sleep, 4 drag
    bool full = false;          ///< round-bellied and drowsy-eyed after a meal
    float lookX = 0.0f;         ///< -1..1 where the eyes look
    float chew = 0.0f;          ///< 0..1 mouth opening
    float sleepFraction = 0.0f; ///< ring countdown while asleep
    float alpha = 1.0f;
};

class Art {
public:
    /// Generate all textures. Needs a window (OpenGL context).
    void build();

    [[nodiscard]] const Texture2D& kitenge(int pattern, int palette) const;
    [[nodiscard]] const Texture2D& light() const { return light_.get(); }
    [[nodiscard]] const Texture2D& vignette() const { return vignette_.get(); }
    [[nodiscard]] const Texture2D& farWall() const { return farWall_.get(); }
    [[nodiscard]] const Texture2D& midLayer() const { return midLayer_.get(); }
    [[nodiscard]] const Texture2D& soilNoise() const { return soilNoise_.get(); }

    // ---- characters (all static: they only need the pose) ----------------------
    static void drawCritter(Vec2 foot, const CritterPose& pose, Color skin, Color shade, float time,
                            Species species = Species::CaneRat);
    static void drawKato(Vec2 foot, const CritterPose& pose, float time);
    static void drawFriend(Vec2 foot, Friend who, const CritterPose& pose, float time);
    static void drawUmbra(Vec2 center, const UmbraPose& pose, float time);
    static void drawTether(Vec2 from, Vec2 to, float time, float alpha);
    static void drawFfene(Vec2 center, float time, float scale = 1.0f);
    static void drawBananaLeaf(Vec2 base, float length, float angle, Color c);
    /// A sweet-potato tuber: food for the village.
    static void drawTuber(Vec2 center, float time, float scale = 1.0f);
    /// A pictorial speech bubble whose tail points down at `tail`.
    static void drawBubble(Vec2 tail, Bubble what, float alpha, float time);
    /// A villagers home behind a character: a painted earth facade with an
    /// arched doorway, mat, calabashes and a little store of tubers.
    /// The wall painting borrows from West African earth architecture
    /// (geometric bands like the painted houses of Tiébélé, wooden "toron"
    /// beams like Sahelian mud-brick buildings). `style` varies the colours.
    static void drawVillageHome(Vec2 foot, int style);

private:
    std::array<rl::Texture, 15> kitenge_{}; // 3 patterns x 5 palettes
    rl::Texture light_;
    rl::Texture vignette_;
    rl::Texture farWall_;
    rl::Texture midLayer_;
    rl::Texture soilNoise_;
};

} // namespace lumbra
