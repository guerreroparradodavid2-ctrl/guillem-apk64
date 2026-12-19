#ifndef FONT_H
#define FONT_H
static const unsigned char FONT_DIG[10][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7}
};
static const unsigned char FONT_ABC[26][5] = {
    {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},{7,4,6,4,4},
    {3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},{5,5,6,5,5},{4,4,4,4,7},
    {5,7,7,5,5},{6,5,5,5,5},{2,5,5,5,2},{6,5,6,4,4},{2,5,5,7,3},{6,5,6,5,5},
    {3,4,2,1,6},{7,2,2,2,2},{5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},
    {5,5,2,2,2},{7,1,2,4,7}
};
static const unsigned char *font_glyph(int ch) {
    static const unsigned char SL[5] = {1,1,2,4,4}, EX[5] = {2,2,2,0,2}, DOT[5] = {0,0,0,0,2}, COL[5] = {0,2,0,2,0}, DASH[5] = {0,0,7,0,0}, NONE[5] = {0,0,0,0,0};
    if (ch >= '0' && ch <= '9') return FONT_DIG[ch - '0'];
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    if (ch >= 'A' && ch <= 'Z') return FONT_ABC[ch - 'A'];
    switch (ch) { case '/': return SL; case '!': return EX; case '.': return DOT; case ':': return COL; case '-': return DASH; default: return NONE; }
}
#endif
