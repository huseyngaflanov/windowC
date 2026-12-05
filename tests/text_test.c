#include "engine.h"
#include <assert.h>
#include <float.h>

static bool failNext;
void *textTestRealloc(void *pointer, size_t size) {
    if (failNext) { failNext=false; return NULL; }
    return realloc(pointer,size);
}
static void empty(PixelGroup group) {
    assert(group.pixels==NULL && group.pixelCount==0);
}
static void bounded(PixelGroup group) {
    for (unsigned int i=0;i<group.pixelCount;i++) {
        assert(group.pixels[i].x<WINDOW_WIDTH);
        assert(group.pixels[i].y<WINDOW_HEIGHT);
    }
}
int main(void) {
    Pixel origin={10,20};
    PixelGroup a=strToPixels("A",origin,1);
    assert(a.pixelCount==18);
    assert(a.pixels[0].x==11 && a.pixels[0].y==20);
    PixelGroup twice=strToPixels("A",origin,2);
    assert(twice.pixelCount==a.pixelCount*4);
    free(twice.pixels);
    PixelGroup pair=strToPixels("A A",origin,1);
    assert(pair.pixelCount==a.pixelCount*2);
    for(unsigned int i=0;i<a.pixelCount;i++) {
        assert(pair.pixels[a.pixelCount+i].x==a.pixels[i].x+12);
        assert(pair.pixels[a.pixelCount+i].y==a.pixels[i].y);
    }
    free(pair.pixels);
    pair=strToPixels("A\r\nA",origin,1);
    assert(pair.pixelCount==36 && pair.pixels[18].x==11 && pair.pixels[18].y==28);
    free(pair.pixels);
    pair=strToPixels("A\tA",origin,1);
    assert(pair.pixelCount==36 && pair.pixels[18].x==35);
    free(pair.pixels);
    PixelGroup fraction=strToPixels("Score: 123",origin,.75f);
    assert(fraction.pixelCount>0);bounded(fraction);free(fraction.pixels);
    PixelGroup clipped=strToPixels("MM",(Pixel){WINDOW_WIDTH-2,WINDOW_HEIGHT-2},4);
    assert(clipped.pixelCount>0);bounded(clipped);free(clipped.pixels);
    char all[96];for(int i=0;i<95;i++) all[i]=(char)(32+i);all[95]=0;
    PixelGroup printable=strToPixels(all,(Pixel){0,0},1);
    assert(printable.pixelCount>0);bounded(printable);free(printable.pixels);
    PixelGroup unknown=strToPixels("\xff",origin,1), question=strToPixels("?",origin,1);
    assert(unknown.pixelCount==question.pixelCount);
    assert(!memcmp(unknown.pixels,question.pixels,unknown.pixelCount*sizeof(Pixel)));
    free(unknown.pixels);free(question.pixels);
    empty(strToPixels(NULL,origin,1));empty(strToPixels("",origin,1));
    empty(strToPixels(" \t\n",origin,1));empty(strToPixels("A",origin,0));
    empty(strToPixels("A",origin,-1));empty(strToPixels("A",origin,NAN));
    empty(strToPixels("A",origin,INFINITY));
    empty(strToPixels("A",(Pixel){WINDOW_WIDTH,0},1));
    PixelGroup huge=strToPixels("M",(Pixel){0,0},FLT_MAX);
    assert(huge.pixelCount==WINDOW_WIDTH*WINDOW_HEIGHT);bounded(huge);free(huge.pixels);
    failNext=true;empty(strToPixels("A",origin,1));
    memset(pixels,0,sizeof(pixels));
    setPixelGroup(a,(Color){255,200,0,255});
    assert(pixels[20][11].r==255 && pixels[20][10].a==0);
    free(a.pixels);
    puts("Text glyphs, scaling, layout, clipping, invalid input and allocation failure passed.");
}
