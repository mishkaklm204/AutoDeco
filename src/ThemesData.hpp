#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

namespace autodeco {

struct GdObjectMapping {
    int blockId;
    int detailId;
    int spikeId;
    int sawId;
    int glowId;
};

struct DecoTheme {
    std::string id;
    std::string name;
    std::string shortLabel;
    std::string styleMode;

    cocos2d::ccColor3B backgroundTop;
    cocos2d::ccColor3B backgroundBottom;
    cocos2d::ccColor3B ground;
    cocos2d::ccColor3B groundAccent;
    cocos2d::ccColor3B blockBase;
    cocos2d::ccColor3B blockDetail;
    cocos2d::ccColor3B outline;
    cocos2d::ccColor3B glow;
    cocos2d::ccColor3B hazard;
    cocos2d::ccColor3B interactive;
    cocos2d::ccColor3B portal;
    cocos2d::ccColor3B deco;

    int glowIntensity;
    float outlineWidth;
    int detailDensity;
    bool blending;
    int objectOpacity;

    GdObjectMapping mapping;
};

inline std::vector<DecoTheme> getBuiltinThemes() {
    return {
        {
            "modern",
            "Современный (Modern)",
            "Модерн",
            "modern",
            { 22, 40, 79 },
            { 43, 94, 163 },
            { 16, 32, 62 },
            { 56, 189, 248 },
            { 248, 250, 252 },
            { 96, 165, 250 },
            { 15, 23, 42 },
            { 125, 211, 252 },
            { 251, 113, 133 },
            { 251, 191, 36 },
            { 52, 211, 153 },
            { 147, 197, 253 },
            28,
            3f,
            65,
            false,
            100,
            { 211, 917, 8, 88, 505 }
        },
        {
            "neon",
            "Неоновый (Neon)",
            "Неон",
            "neon",
            { 10, 7, 26 },
            { 31, 17, 59 },
            { 7, 5, 18 },
            { 34, 211, 238 },
            { 17, 16, 38 },
            { 34, 211, 238 },
            { 34, 211, 238 },
            { 232, 121, 249 },
            { 244, 63, 94 },
            { 250, 204, 21 },
            { 56, 189, 248 },
            { 168, 85, 247 },
            88,
            2.5f,
            80,
            true,
            96,
            { 1, 1011, 103, 88, 1012 }
        },
        {
            "tech",
            "Техно / Индастриал",
            "Техно",
            "tech",
            { 22, 27, 34 },
            { 38, 47, 59 },
            { 17, 21, 27 },
            { 245, 158, 11 },
            { 47, 57, 71 },
            { 75, 90, 110 },
            { 11, 14, 20 },
            { 245, 158, 11 },
            { 245, 158, 11 },
            { 251, 146, 60 },
            { 56, 189, 248 },
            { 100, 116, 139 },
            36,
            3f,
            95,
            false,
            100,
            { 117, 675, 39, 89, 505 }
        },
        {
            "retro",
            "Ретро-сетка (Wireframe)",
            "Ретро",
            "retro",
            { 8, 18, 14 },
            { 15, 36, 28 },
            { 5, 12, 9 },
            { 52, 211, 153 },
            { 12, 31, 23 },
            { 16, 185, 129 },
            { 110, 231, 183 },
            { 52, 211, 153 },
            { 251, 113, 133 },
            { 253, 224, 71 },
            { 45, 212, 191 },
            { 5, 150, 105 },
            48,
            2f,
            75,
            true,
            100,
            { 5, 690, 8, 99, 1012 }
        },
        {
            "art",
            "Арт-закат (Sunset Art)",
            "Арт",
            "art",
            { 59, 30, 74 },
            { 224, 109, 83 },
            { 36, 20, 46 },
            { 253, 186, 116 },
            { 51, 30, 62 },
            { 122, 56, 92 },
            { 26, 15, 33 },
            { 253, 186, 116 },
            { 244, 63, 94 },
            { 253, 230, 138 },
            { 249, 168, 212 },
            { 194, 89, 117 },
            62,
            2f,
            70,
            true,
            98,
            { 211, 1756, 1715, 678, 1888 }
        },
        {
            "space",
            "Космос / Эфир (Glow)",
            "Космос",
            "space",
            { 6, 11, 25 },
            { 23, 37, 84 },
            { 4, 8, 18 },
            { 96, 165, 250 },
            { 15, 27, 61 },
            { 59, 130, 246 },
            { 147, 197, 253 },
            { 96, 165, 250 },
            { 244, 114, 182 },
            { 224, 242, 254 },
            { 129, 140, 248 },
            { 56, 189, 248 },
            82,
            2f,
            85,
            true,
            88,
            { 211, 918, 1715, 88, 1012 }
        },
        {
            "nature",
            "Природа / Руины",
            "Природа",
            "nature",
            { 26, 48, 43 },
            { 61, 99, 84 },
            { 22, 36, 31 },
            { 101, 163, 13 },
            { 75, 85, 77 },
            { 107, 120, 109 },
            { 30, 38, 32 },
            { 163, 230, 53 },
            { 220, 38, 38 },
            { 250, 204, 21 },
            { 74, 222, 128 },
            { 77, 124, 15 },
            18,
            3f,
            90,
            false,
            100,
            { 40, 162, 144, 187, 505 }
        },
        {
            "minimal",
            "Минимализм (Layout+)",
            "Минимал",
            "minimal",
            { 226, 232, 240 },
            { 203, 213, 225 },
            { 30, 41, 59 },
            { 15, 23, 42 },
            { 255, 255, 255 },
            { 148, 163, 184 },
            { 15, 23, 42 },
            { 100, 116, 139 },
            { 220, 38, 38 },
            { 217, 119, 6 },
            { 2, 132, 199 },
            { 148, 163, 184 },
            0,
            2f,
            35,
            false,
            100,
            { 211, 1, 8, 88, 0 }
        }
    };
}

} // namespace autodeco
