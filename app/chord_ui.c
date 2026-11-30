/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Wilson */
/* Included by app.c: code-drawn keyboards, using the existing strip canvas and fonts.
 * Lit keys are sounding MIDI notes, including voicings, strum and arp. When REC is armed they preview the
 * assignment instead. The Easy Chord diagram shows available modifier keys to the left of an example C root. */

#define CH_UI_ACCENT C_HI                /* the theme's (app.c theme_t) */
#define CH_UI_MOD (thm->mod)
#define CH_UI_PAPER (thm->key_white)
#define CH_UI_MUTED C_GRAY
#define CH_UI_LINE C_LINE
#define CH_UI_RED (thm->red)

/* The no-radio firmware is freestanding: do not require the Bluetooth shim's strlen/strcmp. */
static unsigned chord_ui_length(const char *s)
{
    unsigned n = 0;
    while (s[n]) n++;
    return n;
}

static int chord_ui_equal(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static void chord_ui_center(int y, const felucca_font_t *font, const char *text, uint16_t color)
{
    cv_text((240 - text_w(font, text)) / 2, y, font, text, color);
}

static void chord_ui_center_at(int x, int y, const felucca_font_t *font, const char *text, uint16_t color)
{
    cv_text(x - text_w(font, text) / 2, y, font, text, color);
}

static int chord_ui_held(const uint8_t notes[16], int note)
{
    return note >= 0 && note < 128 && (notes[note >> 3] >> (note & 7) & 1u);
}

static unsigned chord_ui_notes(const preset_t *pr, uint8_t notes[16])
{
    unsigned n, count = 0;
    memset(notes, 0, 16);
    for (n = 0; n < 128u; n++) {
        if (ui.nr.refs[pr->key_ch & 15u][n] || ui.nr.refs[chord_pad_channel(pr)][n]) {
            notes[n >> 3] |= (uint8_t)(1u << (n & 7));
            count++;
        }
    }
    return count;
}

/* A proportional piano, with black keys over white ones. The range is inclusive, starts on a white key,
 * and may grow beyond two octaves for spread/2X voicings. Labelled Cs make octave placement unambiguous. */
static void chord_ui_keyboard(int x, int y, int w, int h, int first, int last,
                               const uint8_t notes[16], int tutorial)
{
    int note, whites = 0, index = 0;
    for (note = first; note <= last; note++)
        if (!ec_is_black(note))
            whites++;
    cv_rect(x, y, w, h, thm->key_gap);   /* the gaps between the white keys */
    for (note = first; note <= last; note++) {
        int left, right, on;
        uint16_t color;
        if (ec_is_black(note))
            continue;
        left = x + index * w / whites;
        right = x + (++index) * w / whites;
        on = chord_ui_held(notes, note);
        color = on ? thm->key_on : CH_UI_PAPER;
        if (tutorial && (note == 55 || note == 57 || note == 59))
            color = RGB(174, 211, 210);
        cv_rect(left, y, right - left - 1, h, color);
        if (on)
            cv_rect(left + 2, y + h - 7, right - left - 5, 3, thm->key_mark);
        if (tutorial && (note == 55 || note == 57 || note == 59 || note == 60)) {
            const char *label = note == 55 ? "9" : note == 57 ? "7" : note == 59 ? "MAJ7" : "C";
            cv_text((left + right - text_w(&FONT_T, label)) / 2, y + h - 20, &FONT_T, label, C_BLACK);
        } else if (!tutorial && note % 12 == 0) {
            char label[8];
            cs_note_name((uint32_t)note, label);
            if (text_w(&FONT_T, label) < right - left)
                cv_text((left + right - text_w(&FONT_T, label)) / 2, y + h - 21, &FONT_T, label, on ? thm->key_mark : C_BLACK);
        }
    }
    index = 0;
    for (note = first; note <= last; note++) {
        int center, bw, left, bh = h * 3 / 5;
        uint16_t color;
        if (!ec_is_black(note)) {
            index++;
            continue;
        }
        center = x + index * w / whites;
        bw = w * 2 / (whites * 3);
        left = center - bw / 2;
        color = chord_ui_held(notes, note) ? thm->key_on : thm->key_black;
        if (tutorial && (note == 56 || note == 58))
            color = RGB(53, 96, 100);
        cv_rect(left - 1, y, bw + 2, bh + 1, thm->key_gap);
        cv_rect(left, y, bw, bh, color);
        if (tutorial && (note == 56 || note == 58)) {
            const char *label = note == 56 ? "SUS4" : "MIN";
            cv_text(center - text_w(&FONT_T, label) / 2, y + 14, &FONT_T, label, C_WHITE);
        } else if (chord_ui_held(notes, note)) {
            cv_rect(left + 2, y + bh - 7, bw - 4, 3, thm->key_mark);
        }
    }
}

static void chord_ui_header(const preset_t *pr, const char *mode)
{
    char status[32];
    cv_text(12, 10, &FONT_B, mode, CH_UI_ACCENT);
    copy_str(status, sizeof status, "BANK ");
    int_text((int32_t)cb.active + 1, status + 5);
    copy_str(status + chord_ui_length(status), sizeof status - chord_ui_length(status), "  P");
    int_text((int32_t)st.active_preset + 1, status + chord_ui_length(status));
    copy_str(status + chord_ui_length(status), sizeof status - chord_ui_length(status), "  CH ");
    int_text((int32_t)pr->key_ch + 1, status + chord_ui_length(status));
    if (chord_pad_channel(pr) != (pr->key_ch & 15u)) {      /* keys / chord pads, e.g. CH 1/2 */
        copy_str(status + chord_ui_length(status), sizeof status - chord_ui_length(status), "/");
        int_text((int32_t)chord_pad_channel(pr) + 1, status + chord_ui_length(status));
    }
    cv_text(218 - text_w(&FONT_XS, status), 12, &FONT_XS, status, CH_UI_MUTED);
    cv_rect(226, 16, 4, 4, ui.ble_conn ? CH_UI_MOD : CH_UI_LINE);
    cv_line(12, 31, 227, 31, CH_UI_LINE);
}

static void chord_ui_easy_help(const preset_t *pr)
{
    uint8_t example[16] = {0};
    example[60 >> 3] = 1u << (60 & 7);
    chord_ui_header(pr, "EASY CHORD");
    chord_ui_center(42, &FONT_M, "C = C MAJOR", T_FG);

    cv_text(48, 75, &FONT_XS, "MODIFIERS", CH_UI_MOD);
    cv_line(50, 91, 121, 91, CH_UI_MOD);
    cv_line(50, 91, 50, 96, CH_UI_MOD);
    cv_line(121, 91, 121, 96, CH_UI_MOD);
    cv_text(136, 75, &FONT_XS, "ROOT", CH_UI_ACCENT);
    cv_line(151, 91, 151, 96, CH_UI_ACCENT);

    /* F3 G3 A3 B3 C4 D4 E4: W3=G3, W2=A3, W1=B3, B2=G#3, B1=A#3, with C4 as the root. The labels inside the keys are the
     * one place FONT_T stays: nothing larger fits */
    chord_ui_keyboard(12, 99, 216, 69, 53, 64, example, 1);
    chord_ui_center(179, &FONT_XS, "Hold root + add a key on its left", CH_UI_MUTED);
    chord_ui_center(201, &FONT_XS, "SEQ REC > PAD: ASSIGN", CH_UI_MUTED);
    chord_ui_center(221, &FONT_B, "PLAY A KEY OR PAD", CH_UI_ACCENT);
}

static void chord_ui_performance(const preset_t *pr)
{
    uint8_t sounding[16], shown[16];
    unsigned active = chord_ui_notes(pr, sounding);
    char name[16], notes_line[80];
    int first = 48 + 12 * st.octave, last, n, lo = 128, hi = -1;
    int preview = ui.rec_arm == REC_ASSIGN && ui.latched_chord.count;

    memcpy(shown, sounding, sizeof shown);
    copy_str(name, sizeof name, ui.chord_name);
    if (ui.arp_on && ui.arp_shown_n && !preview) {
        /* The arp plays one note at a time: show the chord it plays from, steady, under the chord's name */
        memcpy(shown, ui.arp_shown, sizeof shown);
        active = ui.arp_shown_n;
    }
    if (preview) {
        memset(shown, 0, sizeof shown);
        for (n = 0; n < ui.latched_chord.count; n++) {
            unsigned note = ui.latched_chord.notes[n];
            shown[note >> 3] |= (uint8_t)(1u << (note & 7));
        }
        cs_chord_format_name(&ui.latched_chord, name);
    } else if (active && !ui.scale_on && ui.keys_on && !ui.pads_on && !ui.arp_on) {
        cs_chord_t detected;
        cs_detect_manual_chord(sounding, &detected, name);
    }

    notes_line[0] = 0;
    for (n = 0; n < 128; n++) {
        if (chord_ui_held(shown, n)) {
            char note[8];
            unsigned used = chord_ui_length(notes_line);
            if (lo > n) lo = n;
            if (hi < n) hi = n;
            cs_note_name((uint32_t)n, note);
            if (used + chord_ui_length(note) + 3 < sizeof notes_line) {
                copy_str(notes_line + used, sizeof notes_line - (uint32_t)used, used ? "  " : "");
                used = chord_ui_length(notes_line);
                copy_str(notes_line + used, sizeof notes_line - (uint32_t)used, note);
            }
        }
    }
    if (hi >= 0)
        first = lo / 12 * 12;
    last = first + 24;
    while (last < hi)
        last += 12;
    if (last > 127)
        last = 127;
    if (hi >= 0) {
        ui.chord_view_first = (uint8_t)first;
        ui.chord_view_last = (uint8_t)last;
    } else if (name[0] && ui.chord_view_last) {
        /* Keep the last keys/pad's range after release, without leaving any keys lit. */
        first = ui.chord_view_first;
        last = ui.chord_view_last;
    }

    chord_ui_header(pr, ui.scale_on ? "EASY CHORD" : "CHORD");
    if (name[0]) {
        const felucca_font_t *font = text_w(&FONT_L, name) <= 216 ? &FONT_L : &FONT_M;
        chord_ui_center(43, font, name, T_FG);
    } else {
        chord_ui_center(45, &FONT_M, "PLAY A CHORD", T_FG);
    }
    if (!notes_line[0])
        copy_str(notes_line, sizeof notes_line, name[0] ? "LAST CHORD" : "Keys or assigned chord pads");
    if (text_w(&FONT_XS, notes_line) > 216) {
        int_text((int32_t)active, notes_line);
        n = (int)chord_ui_length(notes_line);
        copy_str(notes_line + n, sizeof notes_line - (uint32_t)n, " NOTES");
    }
    chord_ui_center(81, &FONT_XS, notes_line, preview ? CH_UI_RED : CH_UI_MUTED);
    chord_ui_keyboard(12, 105, 216, 79, first, last, shown, 0);

    if (ui.chord_help == CHORD_HELP_ASSIGN) {
        chord_ui_center(202, &FONT_B, "SEQ REC  >  TAP A PAD", CH_UI_ACCENT);
        chord_ui_center(222, &FONT_XS, "Assign the active chord", CH_UI_MUTED);
    } else if (ui.bank_del_arm) {
        char ask[32] = "DELETE BANK ";
        int_text((int32_t)cb.active + 1, ask + 12);
        copy_str(ask + chord_ui_length(ask), sizeof ask - chord_ui_length(ask), "?");
        cv_rect(12, 199, 216, 21, thm->prompt_bg);
        chord_ui_center(201, &FONT_B, ask, CH_UI_RED);
        chord_ui_center(223, &FONT_XS, "< + > AGAIN: DELETE", CH_UI_MUTED);
    } else if (ui.rec_arm == REC_ERASE) {
        cv_rect(12, 199, 216, 21, thm->prompt_bg);
        chord_ui_center(201, &FONT_B, "TAP PADS TO ERASE", CH_UI_RED);
        chord_ui_center(223, &FONT_XS, "SEQ REC: DONE", CH_UI_MUTED);
    } else if (ui.rec_arm) {
        cv_rect(12, 199, 216, 21, thm->prompt_bg);
        chord_ui_center(201, &FONT_B, "TAP A PAD TO ASSIGN", CH_UI_RED);
        chord_ui_center(223, &FONT_XS, "SEQ REC: ERASE MODE", CH_UI_MUTED);
    } else if (plat_ms() < ui.msg_until && !chord_ui_equal(ui.msg[0], "CHORD") &&
               !chord_ui_equal(ui.msg[0], "SCALE ON")) {
        /* a control's message, large: K1-K4's setting, the bank, a pad */
        chord_ui_center(196, &FONT_XS, ui.msg[0], CH_UI_MUTED);
        chord_ui_center(214, &FONT_B, ui.msg[1], CH_UI_ACCENT);
    } else {
        /* K1-K4 as on the main view: their names and values */
        int i;
        for (i = 0; i < 4; i++) {
            const char *kn;
            char val[12];
            top_knob(pr, i, &kn, val, sizeof val);
            chord_ui_center_at(30 + i * 60, 196, &FONT_XS, kn, CH_UI_MUTED);
            chord_ui_center_at(30 + i * 60, 214, &FONT_B, val, CH_UI_ACCENT);
        }
    }
}

static void draw_chord_view(const preset_t *pr)
{
    int y;
    /* Two 120-row transfers fit the existing canvas; no full-screen framebuffer or added pool RAM. */
    for (y = 0; y < 240; y += 120) {
        cv_begin(240, 120, T_BG);
        cv_oy = -y;
        if (ui.chord_help == CHORD_HELP_EASY)
            chord_ui_easy_help(pr);
        else
            chord_ui_performance(pr);
        cv_blit(0, (uint32_t)y);
    }
}
