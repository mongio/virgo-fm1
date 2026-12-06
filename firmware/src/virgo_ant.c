/* SPDX-License-Identifier: GPL-3.0-only */
/* 0.7 ANTENNA (ENV, third): the FM-1's Wi-Fi as a receiver, only listening. No network is joined: the beacons the
 * networks around send (their name, their channel) and how strong each arrives. Taken from Mariotronics (mt_air.h,
 * the FIELD RECEIVER) and its Wi-Fi driver (hal/fm1_wifi.h, Optimist's, with JieLi's coexistence words fm1_wifi_wlc.h).
 *
 *   POTENZA   how strong the network the antenna follows arrives (RETE: AUTO the strongest, or one by name)
 *   ETERE     how much it moves: its frames and how its power changes (people walking, phones, the room)
 *   RETI      how many networks are heard
 * The three are MOD sources (MOD A, MOD B); SOGLIA: ETERE over it, an event (a detection); ANTENNA:
 *   ASCOLTO   it only listens (the sources, the detections)
 *   SINTONIA  the RADIO tunes itself: the networks are stations on the dial (a place each, from its address), the
 *             needle goes to the one followed; a weak signal slips off it, the ether shakes it
 *   MISTA     the needle stays where SINTONIA puts it, and the ether moves it around there
 * The radio is Bluetooth's: only in VIRGO + Bluetooth (the other package has no radio start-up). The simulators
 * (the editor, the host) hear five networks of their own. Included by virgo.c, after the RUN. */
#define ANT_N 8u
typedef struct {
    uint8_t id[6], ch, pos;                         /* its address, its channel, its place on the dial (0 .. 100) */
    char name[13];
    int16_t dbm;
    uint16_t traffic;                               /* its frames since the last sample */
    uint32_t last;                                  /* when last heard */
} ant_sta_t;
static ant_sta_t ant_st[ANT_N];
static uint32_t ant_count, ant_ch, ant_scan_at, ant_sample_at, ant_det_t, ant_frames;
static int32_t ant_started, ant_pick = -1, ant_prev_dbm, ant_armed = 1, ant_dial_q8 = -1;
static int32_t ant_f_pow, ant_f_eth, ant_f_net;   /* filtered, Q15 */
static uint8_t ant_hist[110][2];                    /* the screen: POTENZA and ETERE, the last 5.5 s */
static uint32_t ant_hist_w;
static uint8_t ant_heat[14];                        /* the screen: the strongest heard on each channel (dBm + 100) */
static uint32_t ant_ph;                             /* the slow swing of SINTONIA / MISTA */
static const char *ant_msg = "";
static uint32_t ant_rx_err, ant_err_run, ant_sw_t, ant_gap_seen, ant_gap_after;   /* 0.7.1: receive errors (all, in a row), the last channel change, a hole in the audio: how long after it */
static int32_t ant_cerca = -1;                      /* 0.7.1 CERCA: the station sought (Q8) */

static void ant_net_name(char *s, uint32_t i)
{
    if (i < ant_count && ant_st[i].name[0]) { cat(s, ant_st[i].name); return; }
    s = cat(s, "RETE ");
    s = cat_u(s, i + 1u);
    cat(s, i < ant_count ? "" : " ?");
}
static int ant_same(const uint8_t *a, const uint8_t *b)
{
    uint32_t i;
    for (i = 0; i < 6u; i++) if (a[i] != b[i]) return 0;
    return 1;
}
/* a frame heard (an 802.11 header, then for a beacon its fields): a network known, its power and traffic; a beacon
 * of a new one, a new station (the oldest silent for 10 s gives way, never the one RETE follows) */
static void ant_receive(const uint8_t *f, uint32_t len, int32_t dbm, uint32_t ch, uint32_t now)
{
    uint32_t i, pos, n, nl = 0, slot, h;
    const uint8_t *nm = 0;
    if (len < 24u || dbm >= 0 || dbm < -120) return;
    ant_frames++;
    if (ch >= 1u && ch <= 13u && dbm + 100 > ant_heat[ch]) ant_heat[ch] = (uint8_t)(dbm + 100);
    for (i = 0; i < ant_count; i++) {
        ant_sta_t *s = &ant_st[i];
        if (ant_same(f + 10, s->id)) {
            if (s->traffic < 60000u) s->traffic++;
            s->dbm = (int16_t)((3 * s->dbm + dbm) / 4);
            s->last = now;
            return;
        }
    }
    if (f[0] != 0x80u || len < 36u) return;         /* only a beacon makes a new one */
    for (pos = 36u; pos + 2u <= len;) {
        uint32_t tag = f[pos++];
        n = f[pos++];
        if (n > len - pos) return;
        if (tag == 0u && n <= 32u) { nm = f + pos; nl = n; }
        if (tag == 3u && n == 1u && f[pos] >= 1u && f[pos] <= 13u) ch = f[pos];
        pos += n;
    }
    if (!nm) return;
    slot = ant_count;
    if (slot == ANT_N) {
        for (slot = 0; slot < ANT_N; slot++)
            if ((int32_t)slot != (int32_t)par[P_RETE] - 1 && now - ant_st[slot].last > 10000u) break;
        if (slot == ANT_N) return;
    } else ant_count++;
    {
        ant_sta_t *s = &ant_st[slot];
        for (i = 0; i < sizeof *s; i++) ((uint8_t *)s)[i] = 0;
        for (i = 0; i < 6u; i++) s->id[i] = f[10 + i];
        for (i = 0; i < nl && i < 12u; i++) { uint32_t c = nm[i]; s->name[i] = c >= 'a' && c <= 'z' ? (char)(c - 32u) : c >= 32u && c < 127u ? (char)c : '?'; }
        if (!nl) cat(s->name, "(NASCOSTA)");
        h = 2166136261u;                            /* its place on the dial: from its address, always the same */
        for (i = 0; i < 6u; i++) h = (h ^ s->id[i]) * 16777619u;
        s->pos = (uint8_t)(4u + h % 93u);
        s->ch = (uint8_t)ch; s->dbm = (int16_t)dbm; s->last = now; s->traffic = 1;
    }
}

#if GRANA_BT && !defined(GRANA_WEB) && !defined(DINGHY_HOST)
#include "fm1_wifi.h"
#include "fm1_wifi_wlc.h"
static uint32_t ant_dma[(FM1_WIFI_RX_MAX + 8u) / 4u];   /* the RX DMA's buffer: in RAM, under FM1_WIFI_DMA_TOP (0x01C20000) */
static int ant_radio_up(void);                     /* virgo_bt.c */
static int ant_hw_start(void)
{
    if (!ant_radio_up()) return 0;
    fm1_wifi_up(fm1_wlc_hi, fm1_wlc_c, FM1_WLC_N);
    fm1_wifi_mac_wr(FM1_WIFI_RX_FILTER, FM1_WIFI_RX_FILTER_ALL);
    return 1;
}
static void ant_tune(uint32_t ch) { fm1_wifi_set_channel(ch); }
static void ant_hw_stop(void) { fm1_wifi_wr(FM1_WL_EN, fm1_wifi_rd(FM1_WL_EN) & ~FM1_WL_EN_WIFI); }
static void ant_poll(uint32_t now)
{
    uint32_t i;
    for (i = 0; i < 2u; i++) {                      /* two frames a pass: the main loop stays quick */
        int32_t n = fm1_wifi_rx(ant_dma, FM1_WIFI_RX_MAX);
        const uint8_t *rx;
        uint32_t len;
        if (n < 0) {                                /* 0.7.1: an error; too many in a row, the antenna stops (ant_step) */
            ant_rx_err++; ant_err_run++;
            break;
        }
        if (n < (int32_t)FM1_WIFI_RXWI) break;
        ant_err_run = 0;
        rx = (const uint8_t *)(ant_dma + 1);
        len = fm1_wifi_rx_mpdu_len(rx);
        if (len <= (uint32_t)n - FM1_WIFI_RXWI) ant_receive(rx + FM1_WIFI_RXWI, len, fm1_wifi_rx_rssi(rx), ant_ch, now);
    }
}
#elif defined(GRANA_WEB) || defined(DINGHY_HOST)
/* the simulators: five networks of their own, on channels 1, 6, 11; someone walks by now and then */
static const char *const ANT_SIM[5] = {"CASA", "VIRGO-CASCINA", "LIGO-HANFORD", "TP-LINK_2G", "FASTWEB"};
static const int8_t ANT_SIMDB[5] = {-48, -63, -71, -79, -86};
static int ant_hw_start(void) { return 1; }
static void ant_tune(uint32_t ch) { (void)ch; }
static void ant_hw_stop(void) {}
static void ant_poll(uint32_t now)
{
    static uint32_t last, walk;
    uint32_t i, k;
    if (now - last < 20u) return;
    last = now;
    if (!(xrand_main() % 250u)) walk = now + 1500u + xrand_main() % 2500u;   /* a walk across the room */
    for (i = 0; i < 5u; i++) {
        uint8_t b[52];
        uint32_t ch = i == 0u || i == 3u ? 1u : i == 1u ? 6u : 11u, nl = 0, frames = 1u + (walk > now ? xrand_main() % 4u : 0u);
        int32_t dbm = ANT_SIMDB[i] + sin_q15((now * 30000u + i * 700000000u) << 2) / 6000 + (walk > now ? (int32_t)(xrand_main() % 13u) - 6 : 0);
        if (ch != ant_ch && !(i == 0u && xrand_main() % 3u)) continue;   /* (the strongest heard next door too) */
        for (k = 0; k < sizeof b; k++) b[k] = 0;
        b[0] = 0x80; b[10] = 0x02; b[11] = 0x1A; b[12] = (uint8_t)(0x11u * i); b[15] = (uint8_t)(i + 1u);
        while (ANT_SIM[i][nl]) { b[38 + nl] = (uint8_t)ANT_SIM[i][nl]; nl++; }
        b[36] = 0; b[37] = (uint8_t)nl;
        b[38 + nl] = 3; b[39 + nl] = 1; b[40 + nl] = (uint8_t)ch;
        for (k = 0; k < frames; k++) ant_receive(b, 41u + nl, dbm, ant_ch, now);
    }
}
#else
static int ant_hw_start(void) { return 0; }        /* VIRGO without Bluetooth: no radio */
static void ant_tune(uint32_t ch) { (void)ch; }
static void ant_hw_stop(void) {}
static void ant_poll(uint32_t now) { (void)now; }
#endif

static void dial_update(void)                       /* the dial the engine hears (it glides there): SINTONIA, or the antenna's */
{
    int32_t man = (int32_t)dial_total() * 256 / 10, m = (int32_t)par[P_ANT];
    if (ant_started == 1 && (m == 2 || m == 4) && ant_dial_q8 >= 0) eng.dial = ant_dial_q8;
    else if (ant_started == 1 && m == 3 && ant_dial_q8 >= 0) { int32_t t = man + ant_dial_q8 - 12800; eng.dial = t < 0 ? 0 : t > 25600 ? 25600 : t; }
    else eng.dial = man;
}

static void ant_step(void)
{
    uint32_t now = fm1_ms, i, mode = par[P_ANT] > 4u ? 0u : par[P_ANT], lisc = par[P_LISC];
    int32_t pick, tp = 0, te = 0, tn = 0, locked;
    if (!mode) {
        if (ant_started == 1) ant_hw_stop();
        if (ant_started) { ant_started = 0; ant_pow = ant_eth = ant_net = 0; ant_f_pow = ant_f_eth = ant_f_net = 0; ant_dial_q8 = -1; dial_update(); }
        return;
    }
    if (!ant_started) {
        ant_started = ant_hw_start() ? 1 : -1;
        ant_count = 0; ant_pick = -1; ant_hist_w = 0; ant_armed = 1;
        for (i = 0; i < sizeof ant_st; i++) ((uint8_t *)ant_st)[i] = 0;
        for (i = 0; i < sizeof ant_heat; i++) ant_heat[i] = 0;
        for (i = 0; i < sizeof ant_hist; i++) ((uint8_t *)ant_hist)[i] = 0;
        ant_ch = 1; ant_scan_at = ant_sample_at = ant_sw_t = now; ant_err_run = 0; ant_cerca = -1;
        if (ant_started == 1) ant_tune(1);
        ant_msg = ant_started == 1 ? "" : GRANA_BT ? "RADIO NON PARTITA (CALIBRAZIONE?)" : "SOLO IN VIRGO + BLUETOOTH";
        if (page == PG_ANT) dirty_hdr = 1;
    }
    if (ant_started < 0) return;
    if (ant_err_run >= 20u) {                       /* 0.7.1: the receiver keeps failing: stop, say so */
        ant_hw_stop(); ant_started = -1; ant_msg = "ANTENNA FERMATA: ERRORI WIFI";
        ant_pow = ant_eth = ant_net = 0; ant_dial_q8 = -1; dial_update(); dirty_hdr = 1;
        learn_say("ANTENNA FERMATA: ERRORI WIFI", 0);
        return;
    }
    if (au_gaps != ant_gap_seen) { ant_gap_seen = au_gaps; ant_gap_after = now - ant_sw_t; }   /* 0.7.1: a hole: how long after a channel change */
    pick = (int32_t)par[P_RETE] - 1;
    locked = pick >= 0 && pick < (int32_t)ant_count;
    if (locked && ant_ch != ant_st[pick].ch && ant_st[pick].ch) { ant_ch = ant_st[pick].ch; ant_tune(ant_ch); ant_sw_t = now; }
    else if (!locked && now - ant_scan_at >= 400u) { ant_ch = ant_ch % 13u + 1u; ant_tune(ant_ch); ant_scan_at = ant_sw_t = now; }   /* 0.7.1: 400 ms a channel (was 180) */
    ant_poll(now);
    if (now - ant_sample_at < 50u) return;
    ant_sample_at = now;
    if (!locked) {                                  /* AUTO: the strongest heard in the last 3 s */
        pick = -1;
        for (i = 0; i < ant_count; i++)
            if (now - ant_st[i].last < 3000u && (pick < 0 || ant_st[i].dbm > ant_st[pick].dbm)) pick = (int32_t)i;
    }
    ant_pick = pick;
    for (i = 0; i < ant_count; i++) if (now - ant_st[i].last < 5000u) tn++;
    if (pick >= 0 && now - ant_st[pick].last < (locked ? 800u : 3000u)) {
        int32_t d = ant_st[pick].dbm, dv = d - ant_prev_dbm;
        tp = (d + 95) * 32767 / 65;                 /* -95 .. -30 dBm */
        te = (int32_t)ant_st[pick].traffic * 2600 + (dv < 0 ? -dv : dv) * 2600;   /* its frames, and how its power moved */
        ant_prev_dbm = d;
    }
    for (i = 0; i < ant_count; i++) ant_st[i].traffic = 0;
    if (tp < 0) tp = 0;
    if (tp > 32767) tp = 32767;
    if (te > 32767) te = 32767;
    tn = tn * 32767 / (int32_t)ANT_N;
    {   /* LISCIATURA: 0 as it comes .. 100 slow (about 5 s) */
        int32_t k = 1 + (int32_t)(lisc * lisc) / 100;
        ant_f_pow += (tp - ant_f_pow) / k;
        ant_f_eth += (te - ant_f_eth) / (k > 1 ? k : 2);   /* (the ether a little smoothed anyway: frames come in bursts) */
        ant_f_net += (tn - ant_f_net) / (k + 4);
    }
    ant_pow = ant_f_pow; ant_eth = ant_f_eth; ant_net = ant_f_net;
    ant_hist[ant_hist_w % 110u][0] = (uint8_t)(ant_f_pow >> 7);
    ant_hist[ant_hist_w % 110u][1] = (uint8_t)(ant_f_eth >> 7);
    ant_hist_w++;
    if (par[P_SOGLIA]) {                            /* SOGLIA: a detection, then not again until the ether falls back */
        int32_t th = (int32_t)par[P_SOGLIA] * 327;
        if (ant_armed && ant_f_eth > th && now - ant_det_t > 250u) {
            ant_armed = 0; ant_det_t = now ? now : 1u;
            run_event();
            learn_say("RIVELAZIONE: ", evlog[0].name);
        } else if (!ant_armed && ant_f_eth < th * 3 / 4) ant_armed = 1;
    }
    ant_ph += 1200000u + (uint32_t)ant_f_eth * 900u;   /* the swing: slow, faster with the ether */
    if (mode >= 2u) {
        int32_t sw = sin_q15(ant_ph);
        if (mode == 4u) {                           /* 0.7.1 CERCA: toward the station of the loudest event; the stronger the network, the nearer */
            int32_t best = -1, ba = 0, off;
            for (i = 0; i < NV; i++) if (vs[i].stage != ST_OFF && vis[i].amp >= ba) { ba = vis[i].amp; best = (int32_t)i; }
            if (best >= 0) ant_cerca = vs[best].e.station;
            if (ant_cerca >= 0) {
                off = (int32_t)(((int64_t)(32767 - (pick >= 0 ? ant_f_pow : 0)) * 5120) >> 15)    /* weak: up to 20 off the station */
                    + (int32_t)(((int64_t)ant_f_eth * 1024) >> 15);                                /* the ether: up to 4 more */
                ant_dial_q8 = ant_cerca + (int32_t)(((int64_t)off * sw) >> 15);
                if (ant_dial_q8 < 0) ant_dial_q8 = 0;
                if (ant_dial_q8 > 25600) ant_dial_q8 = 25600;
            }
        } else if (mode == 2u) {                           /* SINTONIA: to the station of the network followed; weak, off it; the ether shakes it */
            if (pick >= 0) {
                int32_t off = (int32_t)(((int64_t)(32767 - ant_f_pow) * 1536) >> 15) + (int32_t)(((int64_t)ant_f_eth * 768) >> 15);
                ant_dial_q8 = (int32_t)ant_st[pick].pos * 256 + (int32_t)(((int64_t)off * sw) >> 15);
                if (ant_dial_q8 < 0) ant_dial_q8 = 0;
                if (ant_dial_q8 > 25600) ant_dial_q8 = 25600;
            }
        } else ant_dial_q8 = 12800 + (int32_t)(((int64_t)ant_f_eth * 2560 * sw) >> 30);   /* MISTA: up to 10 around SINTONIA */
    } else ant_dial_q8 = -1;
    dial_update();
}
