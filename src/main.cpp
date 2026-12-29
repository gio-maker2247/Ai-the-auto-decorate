#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>
#include <Geode/ObjectIDs.hpp>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <fmt/format.h>

using namespace geode::prelude;

namespace ai_decorator {
struct Palette { float mainHue; float detailHue; float accentHue; };

static std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}
static Palette paletteFor(const std::string& rawStyle) {
    const auto style = lower(rawStyle);
    if (style.find("ice") != std::string::npos) return {190.f, 210.f, 165.f};
    if (style.find("void") != std::string::npos) return {265.f, 285.f, 225.f};
    if (style.find("fantasy") != std::string::npos) return {285.f, 45.f, 165.f};
    if (style.find("anime") != std::string::npos) return {325.f, 195.f, 45.f};
    if (style.find("minecraft") != std::string::npos) return {105.f, 35.f, 165.f};
    if (style.find("fire") != std::string::npos) return {12.f, 35.f, 52.f};
    if (style.find("cyberpunk") != std::string::npos) return {285.f, 185.f, 325.f};
    if (style.find("neon") != std::string::npos) return {185.f, 285.f, 45.f};
    return {205.f, 255.f, 45.f};
}
static void number(std::ostringstream& out, float value) {
    out << std::fixed << std::setprecision(2) << value;
}
static void appendObject(std::ostringstream& out, int id, float x, float y,
    float sx, float sy, float rotation, float mainHue, float detailHue, int z) {
    // Keep the vanilla white base channel and apply valid per-object HSV offsets.
    auto writeHSV = [&](float hue) {
        int h = static_cast<int>(hue + 0.5f);
        h %= 360;
        if (h < 0) h += 360;
        out << h << "a100a100a1a1";
    };
    out << "1," << id << ",2,"; number(out,x); out << ",3,"; number(out,y);
    out << ",6,"; number(out,rotation);
    out << ",21,1011,22,1011,24,1,25," << z << ",128,";
    number(out,sx); out << ",129,"; number(out,sy);
    out << ",41,1,42,1,43,"; writeHSV(mainHue);
    out << ",44,"; writeHSV(detailHue);
    out << ";";
}
static void appendDecoratedBlock(std::ostringstream& out, GameObject* source,
    const Palette& palette, const std::string& rawStyle, const std::string& rawFeature, bool lowDetail, bool interiorDecoration, int variation) {
    const auto style = lower(rawStyle);
    const auto feature = lower(rawFeature);
    const auto pos = source->getPosition();
    const float sx = std::max(0.1f, source->m_scaleX);
    const float sy = std::max(0.1f, source->m_scaleY);
    const float rotation = source->getRotation();
    constexpr int mech = 76, bevel = 70, inner = 73, mechTop = 77;
    constexpr int mechInner = 80, bevelOuter = 71, bevelInner = 72, mechCorner = 78;
    const bool minimal = feature.find("minimal") != std::string::npos;
    const bool ornate = feature.find("ornate") != std::string::npos;
    const bool crystal = feature.find("crystal") != std::string::npos;
    const bool tech = feature.find("tech") != std::string::npos;
    const float unitX = 15.f * sx, unitY = 15.f * sy;
    const float main = palette.mainHue + (variation % 4) * 3.f;
    const float detail = palette.detailHue, accent = palette.accentHue;
    int count = 0;
    auto piece = [&](int id, float ox, float oy, float scale, float angle,
                     float h1, float h2, int z) {
        appendObject(out,id,pos.x+ox*unitX,pos.y+oy*unitY,
            sx*scale,sy*scale,rotation+angle,h1,h2,z);
        ++count;
    };
    // Each theme has a different silhouette/layout, not merely a different
    // selection of IDs inside the same concentric-square template.
    if (style.find("anime") != std::string::npos) {
        // Emblem: bold center, four separated corner petals and side accents.
        piece(bevel,0,0,.92f,0,main,detail,3);
        piece(mechTop,0,0,.61f,0,detail,accent,4);
        piece(bevelInner,0,0,.34f,0,accent,main,5);
        if (!minimal && !lowDetail) {
            for (int x : {-1,1}) for (int y : {-1,1})
                piece(bevelOuter,x*.36f,y*.36f,.20f,45,main,accent,6);
            piece(mechCorner,-.40f,0,.17f,0,accent,detail,6);
            piece(mechCorner,.40f,0,.17f,0,accent,detail,6);
        }
    } else if (style.find("fantasy") != std::string::npos) {
        // Crystal crest: diamond-oriented frame with four facet shards.
        piece(bevelOuter,0,0,.91f,45,main,detail,3);
        piece(bevelInner,0,0,.66f,45,detail,accent,4);
        piece(inner,0,0,.39f,45,accent,main,5);
        if (!minimal && !lowDetail) {
            piece(mechCorner,0,-.39f,.22f,0,main,accent,6);
            piece(mechCorner,0,.39f,.22f,180,main,accent,6);
            piece(bevelOuter,-.39f,0,.20f,90,accent,detail,6);
            piece(bevelOuter,.39f,0,.20f,-90,accent,detail,6);
            if (ornate || crystal) piece(bevelInner,0,0,.18f,45,detail,main,7);
        }
    } else if (style.find("cyberpunk") != std::string::npos) {
        // Asymmetric circuit panel: offset core, rails and terminal nodes.
        piece(mech,.0f,0,.94f,0,main,detail,3);
        piece(mechInner,-.12f,.10f,.57f,0,detail,accent,4);
        piece(mechTop,.16f,-.12f,.31f,0,accent,main,5);
        if (!minimal && !lowDetail) {
            piece(mechCorner,-.39f,.34f,.19f,0,accent,detail,6);
            piece(mechCorner,.39f,-.34f,.19f,180,accent,detail,6);
            piece(bevelOuter,-.40f,-.28f,.14f,90,main,accent,6);
            piece(bevelOuter,.40f,.28f,.14f,-90,main,accent,6);
            if (tech) {
                piece(mechTop,0,.40f,.12f,90,detail,accent,7);
                piece(mechTop,0,-.40f,.12f,90,detail,accent,7);
            }
        }
    } else if (style.find("minecraft") != std::string::npos) {
        // Pixel/grid tile: nine distinct square cells, not a nested frame.
        const int cells[3][3]={{mech,mechTop,mech},{mechTop,mechInner,mechTop},{mech,mechTop,mech}};
        for (int x=-1;x<=1;++x) for (int y=-1;y<=1;++y) {
            if (lowDetail && (x != 0 || y != 0)) continue;
            const int id=cells[y+1][x+1];
            const float hue=((x+y)&1)?detail:main;
            piece(id,x*.29f,y*.29f,.25f,0,hue,(x==0&&y==0)?accent:detail,3+((x==0&&y==0)?2:0));
        }
        if (!minimal && (ornate || tech))
            piece(bevelOuter,0,0,.94f,0,accent,detail,7);
    } else if (style.find("fire") != std::string::npos) {
        // Rising stepped flame: stacked plates taper upward.
        piece(bevel,0,-.16f,.91f,0,main,detail,3);
        piece(bevelOuter,0,.13f,.64f,45,detail,accent,4);
        piece(mechTop,0,.34f,.35f,0,accent,main,5);
        if (!minimal && !lowDetail) {
            piece(bevelOuter,-.34f,-.30f,.24f,-25,main,accent,6);
            piece(bevelOuter,.34f,-.30f,.24f,25,main,accent,6);
            piece(mechCorner,0,.48f,.16f,0,accent,detail,7);
            if (ornate) {
                piece(mechCorner,-.19f,.10f,.13f,-35,detail,accent,7);
                piece(mechCorner,.19f,.10f,.13f,35,detail,accent,7);
            }
        }
    } else if (style.find("ice") != std::string::npos) {
        // Frosted snowflake: six radial arms around a small crystal center.
        piece(inner,0,0,.52f,45,main,detail,3);
        piece(bevelOuter,0,0,.25f,45,accent,main,5);
        if (!minimal && !lowDetail) {
            for (int i=0;i<4;++i) {
                const float angle=static_cast<float>(i)*90.f;
                const float dx=(i==0?0.f:(i==1?.36f:(i==2?0.f:-.36f)));
                const float dy=(i==0?.36f:(i==1?0.f:(i==2?-.36f:0.f)));
                piece(bevel,dx,dy,.25f,angle,detail,accent,4);
                piece(mechCorner,dx*1.35f,dy*1.35f,.13f,angle,accent,main,6);
            }
            if (crystal) piece(inner,0,0,.16f,45,detail,accent,7);
        }
    } else {
        // Neon: centered double frame with four bright corner terminals.
        piece(mech,0,0,.94f,0,main,detail,3);
        piece(bevel,0,0,.72f,0,detail,accent,4);
        piece(mechTop,0,0,.43f,0,accent,main,5);
        if (!minimal && !lowDetail) {
            for (int x : {-1,1}) for (int y : {-1,1})
                piece(mechCorner,x*.37f,y*.37f,.18f,45,accent,detail,6);
            if (tech) {
                piece(mechInner,-.39f,0,.12f,90,detail,accent,7);
                piece(mechInner,.39f,0,.12f,90,detail,accent,7);
            }
        }
    }

    // FEATURE is a second design layer applied to EVERY theme, so Anime + Tech,
    // Fantasy + Glow, Cyberpunk + Crystal, etc. all get distinct combinations.
    // These are still only original vanilla decorative panel/corner objects.
    if (!minimal && !lowDetail) {
        if (feature.find("glow") != std::string::npos) {
            piece(bevelOuter,-.38f,-.38f,.16f,45,accent,detail,7);
            piece(bevelOuter,.38f,-.38f,.16f,45,accent,detail,7);
            piece(bevelOuter,-.38f,.38f,.16f,45,accent,detail,7);
            piece(bevelOuter,.38f,.38f,.16f,45,accent,detail,7);
            piece(mechTop,0,0,.13f,0,accent,main,8);
        } else if (tech) {
            piece(mechTop,-.39f,0,.13f,90,detail,accent,7);
            piece(mechTop,.39f,0,.13f,90,detail,accent,7);
            piece(mechTop,0,-.39f,.13f,0,detail,accent,7);
            piece(mechTop,0,.39f,.13f,0,detail,accent,7);
            piece(mechCorner,-.39f,-.39f,.12f,0,accent,main,8);
            piece(mechCorner,.39f,.39f,.12f,180,accent,main,8);
        } else if (ornate) {
            piece(bevelOuter,-.39f,-.39f,.19f,45,detail,accent,7);
            piece(bevelOuter,.39f,-.39f,.19f,45,detail,accent,7);
            piece(bevelOuter,-.39f,.39f,.19f,45,detail,accent,7);
            piece(bevelOuter,.39f,.39f,.19f,45,detail,accent,7);
            piece(mechCorner,0,-.42f,.14f,0,accent,detail,8);
            piece(mechCorner,0,.42f,.14f,180,accent,detail,8);
        } else if (crystal) {
            piece(bevelInner,0,-.40f,.20f,45,detail,accent,7);
            piece(bevelInner,.40f,0,.20f,135,detail,accent,7);
            piece(bevelInner,0,.40f,.20f,225,detail,accent,7);
            piece(bevelInner,-.40f,0,.20f,315,detail,accent,7);
            piece(inner,0,0,.14f,45,accent,main,8);
        }
    }
    // Interior is designed as a layered, authored-looking block face.
    // Avoid the old 5x5 tile carpet: each theme gets a focal emblem, framing,
    // structural side pieces and a variation-specific arrangement.
    if (interiorDecoration) {
        const int variant = ((variation % 4) + 4) % 4;
        const float side = (variant == 1 || variant == 3) ? -1.f : 1.f;
        const float turn = static_cast<float>(variant) * 90.f;
        // Recessed face and inner frame establish depth before the theme motif.
        piece(inner, 0.f, 0.f, .76f, 0.f, main, detail, 8);
        piece(bevelInner, 0.f, 0.f, .64f, 0.f, detail, accent, 9);
        if (!minimal) {
            piece(mechTop, -.34f, -.34f, .17f, 0.f, accent, detail, 10);
            piece(mechTop, .34f, -.34f, .17f, 90.f, accent, detail, 10);
            piece(mechTop, -.34f, .34f, .17f, 270.f, accent, detail, 10);
            piece(mechTop, .34f, .34f, .17f, 180.f, accent, detail, 10);
        }

        if (style.find("anime") != std::string::npos) {
            // Hero crest: broad shoulders, tapered center and offset highlights.
            piece(mechInner, 0.f, 0.f, .43f, turn, accent, main, 11);
            piece(bevelOuter, -.25f * side, -.05f, .25f, -28.f * side + turn, detail, accent, 12);
            piece(bevelOuter, .25f * side, -.05f, .25f, 28.f * side + turn, detail, accent, 12);
            piece(mechCorner, 0.f, .25f, .20f, turn, accent, detail, 13);
            if (!lowDetail) {
                piece(mechTop, -.30f * side, .23f, .13f, 45.f + turn, main, accent, 13);
                piece(mechTop, .30f * side, .23f, .13f, -45.f + turn, main, accent, 13);
                piece(inner, .16f * side, -.25f, .12f, turn, accent, main, 14);
            }
        } else if (style.find("fantasy") != std::string::npos) {
            // Layered gemstone sigil with four separated facets.
            piece(bevelOuter, 0.f, 0.f, .42f, 45.f + turn, accent, main, 11);
            piece(inner, 0.f, 0.f, .27f, 45.f + turn, detail, accent, 12);
            piece(mechCorner, 0.f, .30f, .17f, turn, main, accent, 13);
            piece(mechCorner, 0.f, -.30f, .17f, 180.f + turn, main, accent, 13);
            if (!lowDetail) {
                piece(bevelInner, -.30f, 0.f, .18f, 135.f + turn, detail, main, 13);
                piece(bevelInner, .30f, 0.f, .18f, 315.f + turn, detail, main, 13);
                piece(mechTop, .18f * side, .18f, .11f, turn, accent, detail, 14);
            }
        } else if (style.find("cyberpunk") != std::string::npos) {
            // Offset control core, data rails and terminal nodes.
            piece(mech, -.06f * side, 0.f, .48f, 0.f, main, detail, 11);
            piece(mechInner, .10f * side, .04f, .28f, 0.f, accent, main, 12);
            piece(mechTop, .10f * side, .04f, .16f, 0.f, detail, accent, 13);
            piece(bevelOuter, -.34f, .22f * side, .16f, 90.f, accent, detail, 13);
            piece(bevelOuter, .34f, -.22f * side, .16f, 90.f, accent, detail, 13);
            if (!lowDetail) {
                piece(mechCorner, -.34f, -.25f * side, .13f, turn, detail, accent, 14);
                piece(mechCorner, .34f, .25f * side, .13f, turn + 180.f, detail, accent, 14);
                piece(mechTop, 0.f, .34f * side, .12f, 90.f, main, accent, 14);
            }
        } else if (style.find("minecraft") != std::string::npos) {
            // Deliberate pixel-art medallion, not a uniform full-face checkerboard.
            const int pixels[3][3] = {
                {mechTop, mech, bevelOuter},
                {mech, mechInner, mechTop},
                {bevelOuter, mechTop, mech}
            };
            for (int px = -1; px <= 1; ++px) {
                for (int py = -1; py <= 1; ++py) {
                    if ((px == 0 && py == 0) || (lowDetail && ((px + py + variant) % 2 != 0))) continue;
                    const float pxX = static_cast<float>(px) * .22f;
                    const float pxY = static_cast<float>(py) * .22f;
                    piece(pixels[py + 1][px + 1], pxX * side, pxY, .17f,
                        ((px + py + variant) % 2) ? 0.f : 90.f,
                        ((px + py) % 2) ? detail : main, accent, 12);
                }
            }
            piece(mechInner, 0.f, 0.f, .25f, 0.f, accent, main, 13);
            piece(mechTop, 0.f, 0.f, .12f, 0.f, detail, accent, 14);
        } else if (style.find("fire") != std::string::npos) {
            // Rising flame crest built from tapered, overlapping plates.
            piece(bevelOuter, 0.f, .12f, .39f, 45.f, accent, main, 11);
            piece(mechCorner, 0.f, .30f, .21f, 0.f, detail, accent, 12);
            piece(bevelInner, -.20f * side, -.10f, .22f, -30.f * side, main, detail, 12);
            piece(bevelInner, .20f * side, -.10f, .22f, 30.f * side, main, detail, 12);
            if (!lowDetail) {
                piece(mechTop, -.31f * side, -.27f, .14f, 25.f, detail, accent, 13);
                piece(mechTop, .31f * side, -.27f, .14f, -25.f, detail, accent, 13);
            }
        } else if (style.find("ice") != std::string::npos) {
            // Faceted frost crystal with a clear center and four long branches.
            piece(bevelOuter, 0.f, 0.f, .38f, 45.f + turn, accent, main, 11);
            piece(inner, 0.f, 0.f, .22f, 45.f + turn, detail, accent, 12);
            piece(bevelInner, 0.f, .29f, .20f, turn, main, accent, 13);
            piece(bevelInner, .29f, 0.f, .20f, 90.f + turn, main, accent, 13);
            piece(bevelInner, 0.f, -.29f, .20f, 180.f + turn, main, accent, 13);
            piece(bevelInner, -.29f, 0.f, .20f, 270.f + turn, main, accent, 13);
            if (!lowDetail) {
                piece(mechCorner, -.22f, .22f, .11f, turn, detail, main, 14);
                piece(mechCorner, .22f, -.22f, .11f, turn + 180.f, detail, main, 14);
            }
        } else {
            // Neon reactor: central core connected to offset corner terminals.
            piece(mech, 0.f, 0.f, .44f, 0.f, main, detail, 11);
            piece(mechInner, 0.f, 0.f, .28f, 0.f, accent, main, 12);
            piece(mechTop, 0.f, 0.f, .15f, 45.f * variant, detail, accent, 13);
            piece(mechTop, -.30f, 0.f, .13f, 90.f, accent, detail, 13);
            piece(mechTop, .30f, 0.f, .13f, 90.f, accent, detail, 13);
            if (!lowDetail) {
                piece(mechCorner, -.27f, .25f * side, .12f, turn, detail, accent, 14);
                piece(mechCorner, .27f, -.25f * side, .12f, turn + 180.f, detail, accent, 14);
            }
        }

        // Feature preset changes the finish without flattening the composition.
        if (!minimal && !lowDetail && (ornate || crystal || tech || feature.find("glow") != std::string::npos)) {
            piece(bevelOuter, -.39f, 0.f, .105f, 45.f + turn, accent, detail, 15);
            piece(bevelOuter, .39f, 0.f, .105f, 45.f + turn, accent, detail, 15);
            if (ornate || crystal) {
                piece(mechCorner, 0.f, -.39f, .105f, turn, detail, accent, 15);
                piece(mechCorner, 0.f, .39f, .105f, 180.f + turn, detail, accent, 15);
            }
        }
    }

    (void)count;
    
}


static bool isSpikeObject(GameObject* object) {
    if (!object || object->m_objectType != GameObjectType::Hazard) return false;
    switch (object->m_objectID) {
        case ObjectID::BlackGradientSpike:
        case ObjectID::HalfBlackGradientSpike:
        case ObjectID::SmallBlackGradientSpike:
        case ObjectID::InvisibleSpike:
        case ObjectID::SmallInvisibleSpike:
        case ObjectID::FakeBlackSpike:
        case ObjectID::IceSpike:
        case ObjectID::HalfIceSpike:
        case ObjectID::SmallIceSpike:
            return true;
        default:
            return false;
    }
}
static void appendDecoratedShape(std::ostringstream& out, GameObject* source,
    const Palette& palette, const std::string& rawStyle, const std::string& rawFeature,
    bool lowDetail, bool interiorDecoration, bool ramp, int variation) {
    const auto style = lower(rawStyle);
    const auto feature = lower(rawFeature);
    const auto pos = source->getPosition();
    const float sx = std::max(0.1f, source->m_scaleX);
    const float sy = std::max(0.1f, source->m_scaleY);
    const float rotation = source->getRotation();
    constexpr int mech = 76, bevel = 70, inner = 73, mechTop = 77;
    constexpr int mechInner = 80, bevelOuter = 71, bevelInner = 72, mechCorner = 78;
    const float unitX = 15.f * sx, unitY = 15.f * sy;
    const float main = palette.mainHue + (variation % 4) * 3.f;
    const float detail = palette.detailHue, accent = palette.accentHue;
    const bool minimal = feature.find("minimal") != std::string::npos;
    const bool ornate = feature.find("ornate") != std::string::npos;
    const bool crystal = feature.find("crystal") != std::string::npos;
    const bool tech = feature.find("tech") != std::string::npos;
    const float radians = rotation * 3.14159265358979323846f / 180.f;
    const float cs = std::cos(radians), sn = std::sin(radians);
    auto piece = [&](int id, float ox, float oy, float scale, float angle,
                     float h1, float h2, int z) {
        const float localX = ox * unitX, localY = oy * unitY;
        const float worldX = localX * cs - localY * sn;
        const float worldY = localX * sn + localY * cs;
        appendObject(out, id, pos.x + worldX, pos.y + worldY,
            sx * scale, sy * scale, rotation + angle, h1, h2, z);
    };

    if (ramp) {
        // Ramp composition follows the diagonal face instead of stamping a square block motif.
        piece(bevelOuter, -.34f, -.25f, .34f, -35.f, main, detail, 3);
        piece(mechTop, -.10f, -.08f, .31f, -35.f, detail, accent, 4);
        piece(bevelInner, .16f, .09f, .28f, -35.f, accent, main, 5);
        if (!lowDetail && !minimal) {
            piece(mechCorner, -.39f, -.30f, .14f, -35.f, accent, detail, 6);
            piece(mechCorner, .37f, .25f, .14f, -35.f, accent, detail, 6);
            piece(bevelOuter, .38f, .27f, .16f, -35.f, detail, accent, 7);
        }
        if (style.find("fantasy") != std::string::npos || style.find("ice") != std::string::npos) {
            piece(inner, .02f, .02f, .20f, 45.f, accent, main, 7);
        } else if (style.find("cyberpunk") != std::string::npos || style.find("minecraft") != std::string::npos) {
            piece(mech, -.23f, -.16f, .16f, -35.f, main, accent, 7);
            piece(mech, .25f, .17f, .16f, -35.f, main, accent, 7);
        } else {
            piece(mechTop, .02f, .02f, .19f, -35.f, accent, detail, 7);
        }
        if (interiorDecoration && !minimal) {
            piece(mechInner, .02f, .02f, .25f, -35.f, detail, accent, 8);
            if (!lowDetail) piece(mechCorner, -.10f, -.08f, .10f, 0.f, accent, main, 9);
        }
    } else {
        // Spike composition: a central crest with paired details kept inside the spike footprint.
        piece(bevelOuter, 0.f, -.10f, .52f, 0.f, main, detail, 3);
        piece(mechTop, 0.f, .12f, .31f, 0.f, detail, accent, 4);
        piece(bevelInner, 0.f, .27f, .18f, 45.f, accent, main, 5);
        if (!lowDetail && !minimal) {
            piece(mechCorner, -.27f, -.19f, .17f, -25.f, accent, detail, 6);
            piece(mechCorner, .27f, -.19f, .17f, 25.f, accent, detail, 6);
            piece(bevel, -.15f, .03f, .13f, -25.f, detail, accent, 7);
            piece(bevel, .15f, .03f, .13f, 25.f, detail, accent, 7);
        }
        if (style.find("fantasy") != std::string::npos || style.find("ice") != std::string::npos) {
            piece(inner, 0.f, .04f, .22f, 45.f, accent, main, 7);
        } else if (style.find("cyberpunk") != std::string::npos || style.find("minecraft") != std::string::npos) {
            piece(mech, 0.f, -.15f, .20f, 0.f, main, accent, 7);
        } else {
            piece(mechTop, 0.f, -.02f, .19f, 0.f, accent, detail, 7);
        }
        if (interiorDecoration && !minimal) {
            piece(mechInner, 0.f, -.04f, .24f, 0.f, detail, accent, 8);
            if (!lowDetail) piece(mechCorner, 0.f, .22f, .10f, 45.f, accent, main, 9);
        }
    }

    // Reuse the selected feature finish on both ramps and spikes.
    if (!lowDetail && !minimal) {
        if (feature.find("glow") != std::string::npos) {
            piece(bevelOuter, ramp ? -.30f : -.22f, ramp ? -.22f : -.16f, .12f, 45.f, accent, detail, 10);
            piece(bevelOuter, ramp ? .30f : .22f, ramp ? .22f : -.16f, .12f, 45.f, accent, detail, 10);
        } else if (tech) {
            piece(mechTop, ramp ? -.25f : -.20f, ramp ? -.18f : -.12f, .10f, 90.f, detail, accent, 10);
            piece(mechTop, ramp ? .25f : .20f, ramp ? .18f : -.12f, .10f, 90.f, detail, accent, 10);
        } else if (ornate || crystal) {
            piece(bevelInner, ramp ? .28f : 0.f, ramp ? .19f : .30f, .12f, 45.f, detail, accent, 10);
        }
    }
}

}
// Real in-editor settings window. Every choice is saved immediately to Geode settings.
class AIADSettingsPanel : public CCLayerColor {
    std::vector<std::string> m_styles{"AI Neon","Cyberpunk","Anime","Fantasy","Minecraft","Fire","Ice"};
    std::vector<std::string> m_features{"Glow","Tech","Ornate","Crystal","Minimal"};
    CCLabelBMFont* m_styleLabel = nullptr;
    CCLabelBMFont* m_featureLabel = nullptr;
    CCLabelBMFont* m_detailLabel = nullptr;
    CCLabelBMFont* m_limitLabel = nullptr;

    void addButton(CCMenu* menu, const char* text, SEL_MenuHandler callback, float x, float y, float scale=0.55f) {
        auto spr=ButtonSprite::create(text,"goldFont.fnt","GJ_button_01.png",scale);
        auto item=CCMenuItemSpriteExtra::create(spr,this,callback);
        item->setPosition({x,y}); menu->addChild(item);
    }
    void addLabel(const char* text, float x, float y, float size=0.42f) {
        auto label=CCLabelBMFont::create(text,"bigFont.fnt");
        label->setScale(size); label->setPosition({x,y}); label->setColor({110,235,255});
        this->addChild(label);
    }
    void refreshValues() {
        auto style=Mod::get()->getSettingValue<std::string>("style-prompt");
        auto feature=Mod::get()->getSettingValue<std::string>("feature-preset");
        auto low=Mod::get()->getSettingValue<bool>("low-detail");
        auto limit=Mod::get()->getSettingValue<int>("max-blocks-per-run");
        m_styleLabel->setString(style.c_str());
        m_featureLabel->setString(feature.c_str());
        m_detailLabel->setString(low?"LOW DETAIL: ON":"LOW DETAIL: OFF");
        auto s=fmt::format("BLOCK LIMIT: {}",limit); m_limitLabel->setString(s.c_str());
    }
    void cycle(std::string key, const std::vector<std::string>& values, int dir) {
        auto current=Mod::get()->getSettingValue<std::string>(key);
        auto it=std::find(values.begin(),values.end(),current);
        int index=it==values.end()?0:static_cast<int>(it-values.begin());
        index=(index+dir+static_cast<int>(values.size()))%static_cast<int>(values.size());
        Mod::get()->setSettingValue<std::string>(key,values[index]); refreshValues();
    }
    void onStylePrev(CCObject*) { cycle("style-prompt",m_styles,-1); }
    void onStyleNext(CCObject*) { cycle("style-prompt",m_styles,1); }
    void onFeaturePrev(CCObject*) { cycle("feature-preset",m_features,-1); }
    void onFeatureNext(CCObject*) { cycle("feature-preset",m_features,1); }
    void onDetail(CCObject*) {
        bool v=Mod::get()->getSettingValue<bool>("low-detail");
        Mod::get()->setSettingValue<bool>("low-detail",!v); refreshValues();
    }
    void onLimitDown(CCObject*) {
        int v=Mod::get()->getSettingValue<int>("max-blocks-per-run");
        Mod::get()->setSettingValue<int>("max-blocks-per-run",std::max(1,v-25)); refreshValues();
    }
    void onLimitUp(CCObject*) {
        int v=Mod::get()->getSettingValue<int>("max-blocks-per-run");
        Mod::get()->setSettingValue<int>("max-blocks-per-run",std::min(500,v+25)); refreshValues();
    }
    void onClose(CCObject*) { this->removeFromParentAndCleanup(true); }
public:
    static AIADSettingsPanel* create() {
        auto ret=new AIADSettingsPanel();
        if(ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
    bool init() override {
        if(!CCLayerColor::initWithColor({5,10,28,225})) return false;
        this->setTouchEnabled(true); this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-500); this->registerWithTouchDispatcher();
        auto win=CCDirector::sharedDirector()->getWinSize();
        auto panel=CCScale9Sprite::create("GJ_square05.png");
        panel->setContentSize({win.width*0.82f,win.height*0.78f});
        panel->setPosition({win.width/2,win.height/2}); this->addChild(panel);
        addLabel("AI AUTO DECORATOR",win.width/2,win.height*.82f,.62f);
        addLabel("NEON BLOCK DESIGN SYSTEM",win.width/2,win.height*.765f,.34f);
        addLabel("STYLE",win.width*.32f,win.height*.68f,.42f);
        addLabel("FEATURE",win.width*.32f,win.height*.54f,.42f);
        addLabel("LOW DETAIL",win.width*.32f,win.height*.40f,.42f);
        addLabel("BLOCK LIMIT",win.width*.32f,win.height*.27f,.42f);
        m_styleLabel=CCLabelBMFont::create("AI Neon","goldFont.fnt"); m_styleLabel->setScale(.52f); m_styleLabel->setPosition({win.width*.52f,win.height*.68f}); this->addChild(m_styleLabel);
        m_featureLabel=CCLabelBMFont::create("Glow","goldFont.fnt"); m_featureLabel->setScale(.52f); m_featureLabel->setPosition({win.width*.52f,win.height*.54f}); this->addChild(m_featureLabel);
        m_detailLabel=CCLabelBMFont::create("LOW DETAIL: OFF","goldFont.fnt"); m_detailLabel->setScale(.42f); m_detailLabel->setPosition({win.width*.52f,win.height*.40f}); this->addChild(m_detailLabel);
        m_limitLabel=CCLabelBMFont::create("BLOCK LIMIT: 250","goldFont.fnt"); m_limitLabel->setScale(.42f); m_limitLabel->setPosition({win.width*.52f,win.height*.27f}); this->addChild(m_limitLabel);
        auto menu=CCMenu::create(); menu->setPosition({0,0}); this->addChild(menu);
        addButton(menu,"<",menu_selector(AIADSettingsPanel::onStylePrev),win.width*.40f,win.height*.68f);
        addButton(menu,">",menu_selector(AIADSettingsPanel::onStyleNext),win.width*.64f,win.height*.68f);
        addButton(menu,"<",menu_selector(AIADSettingsPanel::onFeaturePrev),win.width*.40f,win.height*.54f);
        addButton(menu,">",menu_selector(AIADSettingsPanel::onFeatureNext),win.width*.64f,win.height*.54f);
        addButton(menu,"TOGGLE",menu_selector(AIADSettingsPanel::onDetail),win.width*.75f,win.height*.40f,.42f);
        addButton(menu,"-",menu_selector(AIADSettingsPanel::onLimitDown),win.width*.40f,win.height*.27f);
        addButton(menu,"+",menu_selector(AIADSettingsPanel::onLimitUp),win.width*.64f,win.height*.27f);
        addButton(menu,"DONE",menu_selector(AIADSettingsPanel::onClose),win.width*.525f,win.height*.17f,.62f);
        addButton(menu,"CLOSE",menu_selector(AIADSettingsPanel::onClose),win.width*.62f,win.height*.17f,.62f);
        refreshValues(); return true;
    }
    bool ccTouchBegan(CCTouch*,CCEvent*) override { return true; }
};

class $modify(AIAD_EditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if(!EditorUI::init(layer)) return false;
        auto menu=this->getChildByID("playback-menu");
        if(!menu) { log::warn("[AI AUTO DECORATOR] playback-menu not found"); return true; }
        auto sprite=ButtonSprite::create("AUTO DECORATE"); sprite->setScale(.78f);
        auto button=CCMenuItemSpriteExtra::create(sprite,this,menu_selector(AIAD_EditorUI::onAIAutoDecorate));
        button->setID("ai-auto-decorator-button"_spr); menu->addChild(button); m_uiItems->addObject(button);
        auto ss=ButtonSprite::create("SETTINGS"); ss->setScale(.78f);
        auto sb=CCMenuItemSpriteExtra::create(ss,this,menu_selector(AIAD_EditorUI::onAIDecoratorSettings));
        sb->setID("ai-auto-decorator-settings-button"_spr); menu->addChild(sb); m_uiItems->addObject(sb);
        menu->updateLayout(); return true;
    }
    void onAIDecoratorSettings(CCObject*) {
        if(auto panel=AIADSettingsPanel::create()) CCDirector::sharedDirector()->getRunningScene()->addChild(panel,1000);
    }
    void onAIAutoDecorate(CCObject*) {
        auto selected=this->getSelectedObjects();
        if(!selected || !selected->count()) { FLAlertLayer::create("AI AUTO DECORATOR","NO OBJECTS FOUND","OK")->show(); return; }
        const auto style=Mod::get()->getSettingValue<std::string>("style-prompt");
        const auto feature=Mod::get()->getSettingValue<std::string>("feature-preset");
        const bool low=Mod::get()->getSettingValue<bool>("low-detail");
        const bool interior=Mod::get()->getSettingValue<bool>("interior-block-decoration");
        const int limit=std::clamp(Mod::get()->getSettingValue<int>("max-blocks-per-run"),1,500);
        const auto palette=ai_decorator::paletteFor(style);
        std::ostringstream data; int processed=0;
        for(auto object:CCArrayExt<GameObject*>(selected)) {
            if(!object || processed>=limit) continue;
            const bool isBlock = object->m_objectType == GameObjectType::Solid;
            const bool isRamp = object->m_objectType == GameObjectType::Slope;
            const bool isSpike = ai_decorator::isSpikeObject(object);
            if(!isBlock && !isRamp && !isSpike) continue;
            // Keep the original gameplay object and collision unchanged.
            // Only separate vanilla decorative pieces are generated around it.
            if (isBlock) {
                ai_decorator::appendDecoratedBlock(data,object,palette,style,feature,low,interior,processed);
            } else {
                ai_decorator::appendDecoratedShape(data,object,palette,style,feature,low,interior,isRamp,processed);
            }
            ++processed;
        }
        if(!processed) { FLAlertLayer::create("AI AUTO DECORATOR","NO SUPPORTED BLOCKS, RAMPS OR SPIKES FOUND","OK")->show(); return; }
        auto generated=m_editorLayer->createObjectsFromString(data.str(),false,false);
        if(!generated || !generated->count()) { FLAlertLayer::create("AI AUTO DECORATOR","DECORATION FAILED - NO DECORATION PIECES WERE CREATED","OK")->show(); return; }
        for(auto object:CCArrayExt<GameObject*>(generated)) if(object) {
            object->m_isDecoration=true; object->m_isDecoration2=true; object->m_isNoTouch=true;
        }
        FLAlertLayer::create("AI AUTO DECORATOR",
            fmt::format("AI STYLE APPLIED\n\nObjects styled: {}\nDecoration layers: {}\nSTYLE: {}\nFEATURE: {}\n\nOriginal blocks and collisions are untouched. Generated pieces are decoration-only.",processed,generated->count(),style,feature),"OK")->show();
    }
};
