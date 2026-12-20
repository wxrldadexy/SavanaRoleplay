// Binco uses the original characters.skin as its stable reference. Temporary
// previews and admin changes must never determine the character's catalogue.
// Model IDs, names and sex: https://open.mp/docs/scripting/resources/skins
// Model aliases: https://wiki.multitheftauto.com/wiki/All_Skins_Page
// Families below are explicit gameplay metadata for stock models only.
// No player names, nationalities, account data or client-provided group IDs.

new const gBincoSkins[] = {
    14, 15, 17, 19, 20, 21, 22, 24, 25, 28, 79, 142, 143, 183,  // M_BLACK
    7, 23, 29, 72, 78, 98, 101, 147, 188, 217, 250, 258, 259, 290,  // M_WHITE
    30, 43, 44, 46, 47, 48, 184, 223,  // M_HISPANIC
    57, 58, 59, 60, 121, 170, 186, 187,  // M_ASIAN
    9, 10, 12, 13, 63, 69, 148, 215, 218, 219, 244,  // F_BLACK
    31, 76, 85, 90, 91, 93, 150, 172, 211, 216, 233,  // F_WHITE
    38, 39, 40, 41, 64, 246,  // F_HISPANIC
    53, 54, 55, 56, 141, 169, 193, 226,  // F_ASIAN
    129, 130, 131  // F_NATIVE
};

// The tens digit is the character gender (0 male, 1 female), 0 is unknown.
// 24/25 use the BBDYG1/2 records despite legacy WBDYG model names.
// 121 = DNB1, 193 = NURGRL3. DNF models have a separate family.
stock SkinGroup(model)
{
    switch (model)
    {
        case 14, 15, 17, 19, 20, 21, 22, 24, 25, 28, 79, 142, 143, 183: return 1;
        case 7, 23, 29, 72, 78, 98, 101, 147, 188, 217, 250, 258, 259, 290: return 2;
        case 30, 43, 44, 46, 47, 48, 184, 223: return 3;
        case 57, 58, 59, 60, 121, 170, 186, 187: return 4;
        case 9, 10, 12, 13, 63, 69, 148, 215, 218, 219, 244: return 11;
        case 31, 76, 85, 90, 91, 93, 150, 172, 211, 216, 233: return 12;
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
