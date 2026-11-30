/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Wilson
 * Checks app/easy_chord.c against results generated from Chordcade's engine. */
#include "easy_chord.h"
#include <stdio.h>
#include <string.h>

struct expected_chord {
    int root;
    const char *suffix;
    int tone_count;
    int tones[EASY_CHORD_MAX_TONES];
};

static const struct {
    int held_count;
    int held[37];
    int chord_count;
    struct expected_chord chords[37];
} vectors[]={
#include "easy_chord_vectors.inc"
};

static unsigned failures, w3_skipped;

static int is_held(const uint8_t set[16], int note)
{
    return note>=0 && note<128 && (set[note>>3]>>(note&7)&1);
}

/* The third white key below root (Easy Chord's W3, Chad37's own 9th), or -1: the same walk as easy_chord.c's */
static int third_white_below(int root)
{
    int whites=0;
    for(int note=root-1; note>=0 && note>=root-16; note--)
        if(!((0x54aU>>(note%12))&1) && ++whites==3)return note;
    return -1;
}

static void fail(unsigned index, const char *what)
{
    printf("vector %u: %s\n",index,what);
    failures++;
}

static void check_vector(unsigned index)
{
    uint8_t held[16]={0};
    struct easy_chord chords[37];
    for(int i=0;i<vectors[index].held_count;i++) {
        int note=vectors[index].held[i];
        held[note>>3]|=(uint8_t)(1U<<(note&7));
    }
    /* Chordcade has no W3: it takes that key as a root of its own. While no root's W3 is held, both resolve a hand the
     * same way, root for root; a hand holding one is Chad37's alone (check_ninths) */
    for(int c=0;c<vectors[index].chord_count;c++) {
        if(is_held(held,third_white_below(vectors[index].chords[c].root))) {
            w3_skipped++;
            return;
        }
    }
    unsigned count=easy_chord_resolve(held,chords,37);
    if((int)count!=vectors[index].chord_count) {
        fail(index,"chord count");
        return;
    }
    for(unsigned c=0;c<count;c++) {
        const struct expected_chord *want=&vectors[index].chords[c];
        if(chords[c].root!=want->root)fail(index,"root");
        if(strcmp(easy_chord_suffix(chords[c].type),want->suffix))fail(index,"type");
        if(chords[c].tone_count!=want->tone_count) {
            fail(index,"tone count");
            continue;
        }
        for(int t=0;t<want->tone_count;t++) {
            if(chords[c].tones[t]!=want->tones[t])fail(index,"tones");
        }
    }
}

static void check_capacity(void)
{
    uint8_t held[16]={0};
    struct easy_chord chords[2];
    /* Three roots far enough apart to stay separate chords. */
    held[60>>3]|=1U<<(60&7);
    held[72>>3]|=1U<<(72&7);
    held[84>>3]|=1U<<(84&7);
    if(easy_chord_resolve(held,chords,2)!=2 || chords[0].root!=84 || chords[1].root!=72) {
        puts("capacity keeps the highest roots");
        failures++;
    }
}

static void check_top_note_clamps(void)
{
    uint8_t tones[EASY_CHORD_MAX_TONES];
    unsigned count=easy_chord_tones(120,EASY_CHORD_MAJ9,tones);
    if(count!=5 || tones[3]!=127 || tones[4]!=127) {
        puts("tones clamp at 127");
        failures++;
    }
}

static void check_names(void)
{
    char name[12];
    easy_chord_name(61,EASY_CHORD_MIN7,name);
    if(strcmp(name,"C# Min7")) {
        puts("name C# Min7");
        failures++;
    }
    /* The longest possible name must fit. */
    easy_chord_name(61,EASY_CHORD_7SUS4,name);
    if(strcmp(name,"C# 7sus4")) {
        puts("name C# 7sus4");
        failures++;
    }
}

static void check_bounds(void)
{
    uint8_t tones[EASY_CHORD_MAX_TONES];
    char name[12]={"untouched"};
    if(easy_chord_tones(128,EASY_CHORD_MAJOR,tones)!=0 ||
       easy_chord_tones(60,EASY_CHORD_TYPES,tones)!=0 ||
       easy_chord_tones(60,EASY_CHORD_MAJOR,0)!=0) {
        puts("tones bounds check");
        failures++;
    }
    if(strcmp(easy_chord_suffix(EASY_CHORD_TYPES),"")!=0) {
        puts("suffix bounds check");
        failures++;
    }
    easy_chord_name(128,EASY_CHORD_MAJOR,name);
    if(name[0]!=0) {
        puts("name root bounds check");
        failures++;
    }
    name[0]='x';
    easy_chord_name(60,EASY_CHORD_TYPES,name);
    if(name[0]!=0) {
        puts("name type bounds check");
        failures++;
    }
    /* 11..15 are chord_scale.h's detected types: not Easy Chord's */
    name[0]='x';
    easy_chord_name(60,11,name);
    if(easy_chord_tones(60,11,tones)!=0 || easy_chord_tones(60,15,tones)!=0 || easy_chord_suffix(13)[0] ||
       name[0]!=0) {
        puts("the detected types' gap");
        failures++;
    }
}

/* W3, Chad37's own modifier: the 9th on what the others make. With C4 as the root: W1 B3, W2 A3, W3 G3, B1 A#3,
 * B2 G#3. Hands Chordcade's vectors cannot check (it takes G3 as a chord of its own) */
static void check_ninths(void)
{
    static const struct {
        int keys[4];
        const char *suffix;
        int count, tones[EASY_CHORD_MAX_TONES];
    } T[]={
        {{55},"Add9",4,{60,64,67,74}},
        {{58,55},"MinAdd9",4,{60,63,67,74}},
        {{57,55},"9",5,{60,64,67,70,74}},
        {{59,55},"Maj9",5,{60,64,67,71,74}},
        {{58,59,55},"Min9",5,{60,63,67,70,74}},
        {{57,56,55},"9sus4",5,{60,65,67,70,74}},
        {{56,55},"Sus4",3,{60,65,67}},           /* no 9th for these */
        {{58,56,55},"Dim7",4,{60,63,66,69}},
        {{59,57,55},"Maj9",5,{60,64,67,71,74}},  /* a 9th already */
        {{59,57,56},"Maj9",5,{60,64,67,71,74}},  /* Chordcade's W1+W2+B2, unchanged */
    };
    char name[12];
    for(unsigned i=0;i<sizeof T/sizeof T[0];i++) {
        uint8_t held[16]={0};
        struct easy_chord chords[4];
        held[60>>3]|=1U<<(60&7);
        for(int k=0;k<4 && T[i].keys[k];k++)held[T[i].keys[k]>>3]|=(uint8_t)(1U<<(T[i].keys[k]&7));
        /* one chord: W3 is the root's, not a root of its own */
        if(easy_chord_resolve(held,chords,4)!=1 || strcmp(easy_chord_suffix(chords[0].type),T[i].suffix) ||
           chords[0].tone_count!=T[i].count) {
            printf("ninth %u: %s\n",i,T[i].suffix);
            failures++;
            continue;
        }
        for(int t=0;t<T[i].count;t++)
            if(chords[0].tones[t]!=T[i].tones[t]) {
                printf("ninth %u: tones\n",i);
                failures++;
                break;
            }
    }
    easy_chord_name(61,EASY_CHORD_MIN_ADD9,name);
    if(strcmp(name,"C# MinAdd9")) {
        puts("name C# MinAdd9");
        failures++;
    }
    if(!w3_skipped) {
        puts("some vectors hold a W3");
        failures++;
    }
}

int main(void)
{
    unsigned count=sizeof vectors/sizeof vectors[0];
    for(unsigned i=0;i<count;i++)check_vector(i);
    check_capacity();
    check_top_note_clamps();
    check_names();
    check_bounds();
    check_ninths();
    printf("%u vectors (%u holding a W3 left to check_ninths), %u failures\n",count,w3_skipped,failures);
    return failures?1:0;
}
