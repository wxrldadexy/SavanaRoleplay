// Binco uses the original characters.skin as its stable reference. Temporary
// previews and admin changes must never determine the character's catalogue.
// Model IDs, names and sex: https://open.mp/docs/scripting/resources/skins
// Model aliases: https://wiki.multitheftauto.com/wiki/All_Skins_Page
// Families below are explicit gameplay metadata for stock models only.
// No player names, nationalities, account data or client-provided group IDs.

// The stock Black/white catalogues include CJ (0), story and uniform models.
// ID 74 is invalid. Keep the five other catalogues and all starter IDs stable.
// Use the open.mp sex for 77 even though the model alias starts with SWM.
// 24/25 use BBDYG1/2 records despite their legacy WBDYG model names.

new const gBincoSkins[] = {
    // M_BLACK
    0, 4, 5, 6, 14, 15, 16, 17, 18, 19, 20, 21, 22, 24, 25,
    28, 51, 66, 67, 79, 80, 83, 86, 102, 103, 104, 105, 106, 107, 134,
    136, 142, 143, 144, 149, 156, 163, 166, 168, 176, 180, 182, 183, 185, 220,
    221, 222, 241, 249, 253, 260, 262, 265, 269, 270, 271, 274, 278, 284, 293,
    296, 297,
    // M_WHITE
    1, 2, 3, 7, 23, 26, 27, 29, 32, 33, 34, 36, 37, 42, 50,
    52, 61, 62, 68, 70, 71, 72, 73, 78, 81, 94, 95, 96, 97, 98,
    99, 100, 101, 111, 112, 113, 119, 124, 125, 126, 127, 135, 137, 147, 153,
    154, 155, 158, 159, 160, 161, 162, 164, 165, 167, 171, 177, 179, 181, 188,
    189, 200, 202, 204, 206, 212, 213, 217, 230, 234, 235, 236, 239, 240, 247,
    248, 250, 252, 254, 255, 258, 259, 261, 264, 266, 268, 272, 277, 279, 280,
    281, 282, 283, 285, 286, 287, 288, 289, 290, 291, 295, 299, 300, 301, 302,
    303, 304, 305, 310, 311,
    // M_HISPANIC
    30, 43, 44, 46, 47, 48, 184, 223,
    // M_ASIAN
    57, 58, 59, 60, 121, 170, 186, 187,
    // F_BLACK
    9, 10, 11, 12, 13, 63, 65, 69, 139, 148, 190, 195, 215, 218, 219,
    238, 243, 244, 245, 256, 307,
    // F_WHITE
    31, 75, 76, 77, 85, 87, 88, 89, 90, 91, 92, 93, 138, 145, 150,
    151, 152, 157, 172, 178, 191, 192, 194, 196, 197, 198, 199, 201, 205, 211,
    214, 216, 231, 232, 233, 251, 257, 263, 306, 308, 309,
    // F_HISPANIC
    38, 39, 40, 41, 64, 246,
    // F_ASIAN
    53, 54, 55, 56, 141, 169, 193, 226,
    // F_NATIVE
    129, 130, 131
};

// The tens digit is the character gender (0 male, 1 female). Group 0 is unknown.
stock SkinGroup(model)
{
    switch (model)
    {
        case 0, 4, 5, 6, 14, 15, 16, 17, 18, 19, 20, 21, 22, 24, 25: return 1;
        case 28, 51, 66, 67, 79, 80, 83, 86, 102, 103, 104, 105, 106, 107, 134: return 1;
        case 136, 142, 143, 144, 149, 156, 163, 166, 168, 176, 180, 182, 183, 185, 220: return 1;
        case 221, 222, 241, 249, 253, 260, 262, 265, 269, 270, 271, 274, 278, 284, 293: return 1;
        case 296, 297: return 1;
        case 1, 2, 3, 7, 23, 26, 27, 29, 32, 33, 34, 36, 37, 42, 50: return 2;
        case 52, 61, 62, 68, 70, 71, 72, 73, 78, 81, 94, 95, 96, 97, 98: return 2;
        case 99, 100, 101, 111, 112, 113, 119, 124, 125, 126, 127, 135, 137, 147, 153: return 2;
        case 154, 155, 158, 159, 160, 161, 162, 164, 165, 167, 171, 177, 179, 181, 188: return 2;
        case 189, 200, 202, 204, 206, 212, 213, 217, 230, 234, 235, 236, 239, 240, 247: return 2;
        case 248, 250, 252, 254, 255, 258, 259, 261, 264, 266, 268, 272, 277, 279, 280: return 2;
        case 281, 282, 283, 285, 286, 287, 288, 289, 290, 291, 295, 299, 300, 301, 302: return 2;
        case 303, 304, 305, 310, 311: return 2;
        case 30, 43, 44, 46, 47, 48, 184, 223: return 3;
        case 57, 58, 59, 60, 121, 170, 186, 187: return 4;
        case 9, 10, 11, 12, 13, 63, 65, 69, 139, 148, 190, 195, 215, 218, 219: return 11;
        case 238, 243, 244, 245, 256, 307: return 11;
        case 31, 75, 76, 77, 85, 87, 88, 89, 90, 91, 92, 93, 138, 145, 150: return 12;
        case 151, 152, 157, 172, 178, 191, 192, 194, 196, 197, 198, 199, 201, 205, 211: return 12;
        case 214, 216, 231, 232, 233, 251, 257, 263, 306, 308, 309: return 12;
        case 38, 39, 40, 41, 64, 246: return 13;
        case 53, 54, 55, 56, 141, 169, 193, 226: return 14;
        case 129, 130, 131: return 15;
    }
    return 0;
}

stock bool:SkinAllowed(gender, baseSkin, model)
{
    if (gender != 0 && gender != 1) return false;
    new group = SkinGroup(baseSkin);
    return group != 0 && group / 10 == gender && SkinGroup(model) == group;
}
