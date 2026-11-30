/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Wilson */
/* Host unit tests for app/chord_scale.c: manual fingered chord detection, Easy Chord with scale-root
 * offset and voicing, Scale-mode keybed mapping (white keys in key, black keys muted), diatonic scale
 * pad chords, non-blocking auto-strum queue, and arpeggiator patterns + external MIDI clock sync. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "chord_scale.h"

typedef struct {
    uint8_t st, d1, d2;
} ev_t;

static ev_t log_ev[256];
static uint32_t log_n;

static uint32_t mock_send(uint32_t st, uint32_t d1, uint32_t d2, uint32_t to)
{
    (void)to;
    if (log_n < 256u) {
        log_ev[log_n].st = (uint8_t)st;
        log_ev[log_n].d1 = (uint8_t)d1;
        log_ev[log_n].d2 = (uint8_t)d2;
        log_n++;
    }
    return NR_ALL_PORTS;
}

static void hold_note(uint8_t held[16], int note)
{
    held[note >> 3] |= (uint8_t)(1u << (note & 7));
}

static void test_manual_chord_and_voicing(void)
{
    uint8_t held[16] = {0};
    cs_chord_t ch;
    char name[16];

    /* C4 - E4 - G4 -> C Maj */
    hold_note(held, 60);
    hold_note(held, 64);
    hold_note(held, 67);
    assert(cs_detect_manual_chord(held, &ch, name) == 3);
    assert(!strcmp(name, "C Maj"));
    assert(ch.count == 3 && ch.notes[0] == 60 && ch.notes[1] == 64 && ch.notes[2] == 67);

    /* Inversions on C Maj (60, 64, 67):
     *   1st -> (64, 67, 72)
     *   2nd -> (67, 72, 76)
     *   3rd -> a triad has none: its 2nd
     * and on C7 (60, 64, 67, 70), 3rd -> (70, 72, 76, 79) */
    {
        uint8_t t1[CS_MAX_NOTES] = {60, 64, 67}, t2[CS_MAX_NOTES] = {60, 64, 67}, t3[CS_MAX_NOTES] = {60, 64, 67};
        uint8_t s3[CS_MAX_NOTES] = {60, 64, 67, 70}, r[CS_MAX_NOTES] = {67, 60, 64};
        assert(cs_apply_voicing(t1, 3, VOICING_INV1, SPREAD_CLOSE) == 3);
        assert(t1[0] == 64 && t1[1] == 67 && t1[2] == 72);
        cs_apply_voicing(t2, 3, VOICING_INV2, SPREAD_CLOSE);
        assert(t2[0] == 67 && t2[1] == 72 && t2[2] == 76);
        cs_apply_voicing(t3, 3, VOICING_INV3, SPREAD_CLOSE);
        assert(t3[0] == 67 && t3[1] == 72 && t3[2] == 76);
        cs_apply_voicing(s3, 4, VOICING_INV3, SPREAD_CLOSE);
        assert(s3[0] == 70 && s3[1] == 72 && s3[2] == 76 && s3[3] == 79);
        cs_apply_voicing(r, 3, VOICING_ROOT, SPREAD_CLOSE);  /* root position sorts */
        assert(r[0] == 60 && r[1] == 64 && r[2] == 67);
    }

    /* Spreads on C Maj: OPEN -> (60, 67, 76); BASS -> (48, 60, 64, 67); OPEN after the 1st inversion -> (64, 72, 79) */
    {
        uint8_t o[CS_MAX_NOTES] = {60, 64, 67}, b[CS_MAX_NOTES] = {60, 64, 67}, oi[CS_MAX_NOTES] = {60, 64, 67};
        uint8_t blo[CS_MAX_NOTES] = {5, 9, 12};
        assert(cs_apply_voicing(o, 3, VOICING_ROOT, SPREAD_OPEN) == 3);
        assert(o[0] == 60 && o[1] == 67 && o[2] == 76);
        assert(cs_apply_voicing(b, 3, VOICING_ROOT, SPREAD_BASS) == 4);
        assert(b[0] == 48 && b[1] == 60 && b[2] == 64 && b[3] == 67);
        cs_apply_voicing(oi, 3, VOICING_INV1, SPREAD_OPEN);
        assert(oi[0] == 64 && oi[1] == 72 && oi[2] == 79);
        assert(cs_apply_voicing(blo, 3, VOICING_ROOT, SPREAD_BASS) == 3);   /* no octave below 5 */
    }

    /* 2X: the chord and the same chord an octave below, sorted; tones below 0 or already sounding are skipped, and a
     * 9th chord (5 tones) doubles to 10 */
    {
        uint8_t d[CS_MAX_NOTES] = {60, 64, 67};
        uint8_t n9[CS_MAX_NOTES] = {60, 64, 67, 70, 74};
        uint8_t lo[CS_MAX_NOTES] = {5, 9, 12};
        uint8_t sp[CS_MAX_NOTES] = {60, 67, 72};
        uint8_t one[CS_MAX_NOTES] = {60};
        uint8_t n = cs_apply_voicing(d, 3, VOICING_ROOT, SPREAD_2X);
        assert(n == 6 && d[0] == 48 && d[1] == 52 && d[2] == 55 && d[3] == 60 && d[4] == 64 && d[5] == 67);
        n = cs_apply_voicing(n9, 5, VOICING_ROOT, SPREAD_2X);
        assert(n == 10 && n9[0] == 48 && n9[4] == 60 && n9[5] == 62 && n9[9] == 74);
        n = cs_apply_voicing(lo, 3, VOICING_ROOT, SPREAD_2X);
        assert(n == 4 && lo[0] == 0 && lo[1] == 5 && lo[2] == 9 && lo[3] == 12);
        n = cs_apply_voicing(sp, 3, VOICING_ROOT, SPREAD_2X);          /* 72 - 12 = 60 is already there */
        assert(n == 5 && sp[0] == 48 && sp[1] == 55 && sp[2] == 60 && sp[3] == 67 && sp[4] == 72);
        n = cs_apply_voicing(one, 1, VOICING_ROOT, SPREAD_2X);
        assert(n == 2 && one[0] == 48 && one[1] == 60);
    }

    /* a pad stores a chord unvoiced and at most CS_CHORD_NOTES tones; loading gives it back */
    {
        cs_chord_t big = {0}, back;
        cs_pad_chord_t pc;
        uint8_t i;
        big.count = 8;
        big.root = 50;
        big.type = 3;
        for (i = 0; i < 8; i++)
            big.notes[i] = (uint8_t)(50 + i);
        cs_pad_chord_store(&pc, &big);
        assert(pc.count == CS_CHORD_NOTES && pc.root == 50 && pc.type == 3 && pc.notes[5] == 55);
        cs_pad_chord_load(&back, &pc);
        assert(back.count == CS_CHORD_NOTES && back.notes[0] == 50 && back.notes[5] == 55 && back.notes[6] == 0);
    }

    /* Easy Chord with Scale Root offset (+2 = D), then the 1st inversion:
     * Holding C4 (60) + B3 (59, W1 below C4 -> Maj7) transposed by +2 -> D Maj7 (62, 66, 69, 73),
     * 1st Inv -> (66, 69, 73, 74). */
    memset(held, 0, sizeof held);
    hold_note(held, 60);
    hold_note(held, 59);
    assert(cs_resolve_easy_chord(held, 2, &ch, name) == 1);
    assert(!strcmp(name, "D Maj7") && ch.count == 4 && ch.notes[0] == 62);
    ch.count = cs_apply_voicing(ch.notes, ch.count, VOICING_INV1, SPREAD_CLOSE);
    assert(ch.count == 4 && ch.notes[0] == 66 && ch.notes[1] == 69 && ch.notes[2] == 73 && ch.notes[3] == 74);

    /* Easy Chord's 9ths: C4 root with W2 (A3) and W3 (G3) -> C 9 (60, 64, 67, 70, 74); with B1 (A#3) and W3 ->
     * C MinAdd9 (60, 63, 67, 74). The detection names the same notes the same way, 9sus4 too */
    memset(held, 0, sizeof held);
    hold_note(held, 60);
    hold_note(held, 57);
    hold_note(held, 55);
    assert(cs_resolve_easy_chord(held, 0, &ch, name) == 1);
    assert(!strcmp(name, "C 9") && ch.type == EASY_CHORD_DOM9 && ch.count == 5 && ch.notes[3] == 70 &&
           ch.notes[4] == 74);
    memset(held, 0, sizeof held);
    hold_note(held, 60);
    hold_note(held, 58);
    hold_note(held, 55);
    assert(cs_resolve_easy_chord(held, 0, &ch, name) == 1);
    assert(!strcmp(name, "C MinAdd9") && ch.count == 4 && ch.notes[1] == 63 && ch.notes[3] == 74);
    {
        static const struct { uint8_t notes[5]; const char *name; } D[] = {
            {{60, 64, 67, 70, 74}, "C 9"},
            {{60, 63, 67, 74}, "C MinAdd9"},
            {{60, 65, 67, 70, 74}, "C 9sus4"},
        };
        uint32_t i, k;
        for (i = 0; i < 3u; i++) {
            uint8_t h9[16] = {0};
            cs_chord_t d9;
            char n9[16];
            for (k = 0; k < 5u && D[i].notes[k]; k++)
                hold_note(h9, D[i].notes[k]);
            cs_detect_manual_chord(h9, &d9, n9);
            assert(!strcmp(n9, D[i].name));
        }
    }
    printf("chord_scale: manual chord detection, Easy Chord offset, and voicings         ok\n");
}

static void test_scale_keys_and_diatonic_pads(void)
{
    cs_chord_t ch;
    char name[16];

    /* Scale-only keybed in D Natural Minor (root = 2, scale = SCALE_NAT_MINOR, octave = 0):
     * Key 0 (C3 white) -> D3 (50), Key 1 (C#3 black) -> -1 (muted), Key 2 (D3 white) -> E3 (52),
     * Key 4 (E3 white) -> F3 (53), Key 5 (F3 white) -> G3 (55). */
    assert(cs_scale_key_note(0, 0, 2, SCALE_NAT_MINOR) == 50);
    assert(cs_scale_key_note(1, 0, 2, SCALE_NAT_MINOR) == -1);
    assert(cs_scale_key_note(2, 0, 2, SCALE_NAT_MINOR) == 52);
    assert(cs_scale_key_note(3, 0, 2, SCALE_NAT_MINOR) == -1);
    assert(cs_scale_key_note(4, 0, 2, SCALE_NAT_MINOR) == 53);
    assert(cs_scale_key_note(5, 0, 2, SCALE_NAT_MINOR) == 55);

    /* Diatonic scale pads in C Major (root = 0, SCALE_MAJOR, FLAVOR_7THS):
     *   Bottom row P8 (degree I triad)  -> C Maj (48, 52, 55)
     *   Bottom row P9 (degree II triad) -> D Min (50, 53, 57)
     *   Top row P0 (degree I 7th)       -> C Maj7 (48, 52, 55, 59)
     *   Top row P4 (degree V 7th)       -> G 7 (55, 59, 62, 65) */
    cs_scale_pad_chord(8, 0, 0, SCALE_MAJOR, FLAVOR_7THS, &ch, name);
    assert(!strcmp(name, "C Maj") && ch.count == 3 && ch.notes[0] == 48 && ch.notes[1] == 52 && ch.notes[2] == 55);

    cs_scale_pad_chord(9, 0, 0, SCALE_MAJOR, FLAVOR_7THS, &ch, name);
    assert(!strcmp(name, "D Min") && ch.count == 3 && ch.notes[0] == 50 && ch.notes[1] == 53 && ch.notes[2] == 57);

    cs_scale_pad_chord(0, 0, 0, SCALE_MAJOR, FLAVOR_7THS, &ch, name);
    assert(!strcmp(name, "C Maj7") && ch.count == 4 && ch.notes[3] == 59);

    cs_scale_pad_chord(4, 0, 0, SCALE_MAJOR, FLAVOR_7THS, &ch, name);
    assert(!strcmp(name, "G 7") && ch.count == 4 && ch.notes[0] == 55 && ch.notes[3] == 65);
    printf("chord_scale: scale white-key mapping, black-key mute, and diatonic pads      ok\n");
}

static void test_auto_strum(void)
{
    note_refs_t nr;
    cs_strum_t st;
    const uint8_t notes[3] = {60, 64, 67};

    note_refs_init(&nr, mock_send);
    cs_strum_init(&st);
    log_n = 0;

    /* Trigger 3-note chord with 30 ms Up strum at t = 100 ms:
     *   t = 100: 60 fires immediately
     *   t = 130: 64 fires
     *   t = 140: release before 67 (t = 160) fires -> 67 is cancelled and only 60 & 64 send Note-Off! */
    cs_strum_trigger(&st, &nr, 0, 0, notes, 3, 100, 30, STRUM_UP, 100);
    assert(log_n == 1 && log_ev[0].st == 0x90 && log_ev[0].d1 == 60);
    assert(cs_strum_pending(&st) == 1);

    cs_strum_tick(&st, &nr, 129);
    assert(log_n == 1);

    cs_strum_tick(&st, &nr, 130);
    assert(log_n == 2 && log_ev[1].st == 0x90 && log_ev[1].d1 == 64);

    /* Early release at t = 140 ms cancels the scheduled 67 at t = 160 ms */
    cs_strum_release_src(&st, &nr, 0);
    assert(!cs_strum_pending(&st));
    assert(note_refs_active(&nr) == 0);
    assert(log_n == 4 && log_ev[2].st == 0x80 && log_ev[3].st == 0x80);

    cs_strum_tick(&st, &nr, 200);
    assert(log_n == 4 && note_refs_active(&nr) == 0);
    printf("chord_scale: non-blocking auto-strum and early release cancellation          ok\n");
}

static void test_arpeggiator(void)
{
    note_refs_t nr;
    cs_arp_t arp;
    cs_chord_t chords[2];
    uint8_t pads[2] = {0, 1};

    memset(chords, 0, sizeof chords);
    chords[0].count = 3;
    chords[0].notes[0] = 60;
    chords[0].notes[1] = 64;
    chords[0].notes[2] = 67;
    chords[1].count = 3;
    chords[1].notes[0] = 62;
    chords[1].notes[1] = 65;
    chords[1].notes[2] = 69;

    note_refs_init(&nr, mock_send);
    cs_arp_init(&arp);
    log_n = 0;

    /* 120 BPM, 1/8 division -> 250 ms step period, 50% gate -> 125 ms gate off */
    cs_arp_tick(&arp, &nr, 0, &chords[0], &pads[0], 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, NULL, 1000);
    assert(log_n == 1 && log_ev[0].st == 0x90 && log_ev[0].d1 == 60);

    cs_arp_tick(&arp, &nr, 0, &chords[0], &pads[0], 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, NULL, 1125);
    assert(log_n == 2 && log_ev[1].st == 0x80 && log_ev[1].d1 == 60);

    cs_arp_tick(&arp, &nr, 0, &chords[0], &pads[0], 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, NULL, 1250);
    assert(log_n == 3 && log_ev[2].st == 0x90 && log_ev[2].d1 == 64);

    cs_arp_tick(&arp, &nr, 0, &chords[0], &pads[0], 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, NULL, 1500);
    assert(log_n == 5 && log_ev[4].st == 0x90 && log_ev[4].d1 == 67);

    /* ARP_CHORD progression mode across two held pads (C Maj -> D Min) */
    cs_arp_stop(&arp, &nr);
    log_n = 0;
    cs_arp_tick(&arp, &nr, 0, chords, pads, 2, 100, 120, ARP_DIV_1_8, ARP_CHORD, 1, 50, NULL, 2000);
    assert(log_n == 3 && arp.active_pad == 0 && log_ev[0].d1 == 60 && log_ev[1].d1 == 64 && log_ev[2].d1 == 67);

    cs_arp_tick(&arp, &nr, 0, chords, pads, 2, 100, 120, ARP_DIV_1_8, ARP_CHORD, 1, 50, NULL, 2250);
    assert(arp.active_pad == 1 && note_refs_active(&nr) == 3);

    cs_arp_stop(&arp, &nr);
    assert(note_refs_active(&nr) == 0);
    printf("chord_scale: arpeggiator Up and full-chord progression modes                 ok\n");
}

/* the arp's rhythm: a rest keeps the notes' order, an accent adds velocity, swing lengthens each pair's first step */
static void test_arp_rhythm(void)
{
    note_refs_t nr;
    cs_arp_t arp;
    cs_chord_t c;
    cs_arp_rhythm_t rh = {CS_ARP_SWING_MIN, 3, 1u << 1, 1u << 2};   /* 3 steps: note, rest, accent */
    uint8_t pad = 0xFF;
    uint32_t i;

    memset(&c, 0, sizeof c);
    c.count = 3;
    c.notes[0] = 60;
    c.notes[1] = 64;
    c.notes[2] = 67;
    note_refs_init(&nr, mock_send);
    cs_arp_init(&arp);
    log_n = 0;

    /* 120 BPM 1/8: steps every 250 ms */
    cs_arp_tick(&arp, &nr, 0, &c, &pad, 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, &rh, 1000);
    assert(log_n == 1 && log_ev[0].d1 == 60 && log_ev[0].d2 == 100 && arp.rh_step == 0);
    cs_arp_tick(&arp, &nr, 0, &c, &pad, 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, &rh, 1250);
    assert(log_n == 2 && log_ev[1].st == 0x80 && arp.rh_step == 1 && !arp.gate_open);    /* the rest */
    cs_arp_tick(&arp, &nr, 0, &c, &pad, 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, &rh, 1500);
    assert(log_n == 3 && log_ev[2].d1 == 64 && log_ev[2].d2 == 127);  /* E, accented (to 127 at most) */
    cs_arp_tick(&arp, &nr, 0, &c, &pad, 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, &rh, 1750);
    assert(log_n == 5 && log_ev[4].d1 == 67 && arp.rh_step == 0);                       /* the pattern again */

    /* 75 % swing: the pair of 500 ms splits 375 + 125 */
    cs_arp_stop(&arp, &nr);
    rh.swing = CS_ARP_SWING_MAX;
    rh.rest = rh.accent = 0;
    log_n = 0;
    cs_arp_tick(&arp, &nr, 0, &c, &pad, 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, &rh, 3000);
    assert(log_n == 1 && arp.next_step_ms == 3375);
    cs_arp_tick(&arp, &nr, 0, &c, &pad, 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, &rh, 3374);
    assert(log_n == 2);                                       /* the gate closed; the next step not yet */
    cs_arp_tick(&arp, &nr, 0, &c, &pad, 1, 100, 120, ARP_DIV_1_8, ARP_UP, 1, 50, &rh, 3375);
    assert(log_n == 3 && arp.next_step_ms == 3500);

    /* MIDI clock at 1/8 (12 clocks a step): with 75 % swing the pair's second step falls on clock 18, not 12 */
    cs_arp_stop(&arp, &nr);
    cs_arp_midi_clock(&arp, 0xFA, ARP_DIV_1_8, CS_ARP_SWING_MAX, 4000);
    arp.ext_step_due = 0;
    for (i = 0; i < 24; i++) {
        cs_arp_midi_clock(&arp, 0xF8, ARP_DIV_1_8, CS_ARP_SWING_MAX, 4000 + i);
        assert(arp.ext_step_due == (i == 0 || i == 18));
        arp.ext_step_due = 0;
    }
    cs_arp_stop(&arp, &nr);
    assert(note_refs_active(&nr) == 0);
    printf("chord_scale: arpeggiator rests, accents and swing (internal and MIDI clock)  ok\n");
}

int main(void)
{
    test_manual_chord_and_voicing();
    test_scale_keys_and_diatonic_pads();
    test_auto_strum();
    test_arpeggiator();
    test_arp_rhythm();
    return 0;
}
