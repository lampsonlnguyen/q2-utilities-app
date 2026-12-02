/* SPDX-License-Identifier: GPL-3.0-only */
#include "utility_icons.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    for(int i=0;i<ICON_COUNT;i++) {
        unsigned pixels=0;
        for(int y=0;y<12;y++) {
            unsigned row=icon_font_12x12[i][y];
            assert((row & ~0xfffu)==0);
            for(unsigned bit=0;bit<12;bit++) pixels+=(row>>bit)&1u;
        }
        assert(pixels>3 && pixels<120);
        for(int j=0;j<i;j++)
            assert(memcmp(icon_font_12x12[i],icon_font_12x12[j],sizeof icon_font_12x12[i])!=0);
    }
    puts("Monochrome utility icon font checks passed");
    return 0;
}
