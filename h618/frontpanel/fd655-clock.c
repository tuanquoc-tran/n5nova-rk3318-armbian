// fd655-clock — front-panel clock for FD655/FD650/TM1650-class 2-wire display
// controllers, driven straight from userspace over the GPIO v2 chardev ABI.
//
// Why userspace: the kernel driver for these chips (tm16xx) is NOT in mainline.
// Armbian carries it as an out-of-tree patch for rockchip64/meson64 only, so the
// sunxi64 kernel this box runs has no CONFIG_TM16XX, and the matching
// linux-headers for the hand-installed 26.8.3 image are not in any repo -- so an
// out-of-tree build is blocked too. The 2-wire protocol is trivial, so we just
// speak it directly.
//
// Hardware (verified empirically on this box, not assumed):
//   clk/SCL = PI5  (gpiochip line 8*32+5  = 261)
//   dat/SDA = PI10 (gpiochip line 8*32+10 = 266)
// Confirmed by: stock-Android vendor DTB (`allwinner,fd655_dev`, leds_clk/leds_dat)
// AND a bit-bang ACK scan that ACKs on these pins, goes silent on floating pins,
// on arbitrary pins, and when SCL/SDA are swapped.
//
// Protocol (FD650/FD655/TM1650 family, "I2C-like" but no address decoding --
// the chip ACKs every command byte, which is why an address scan lights up all 128):
//   0x48 <ctrl>  display control: bit0 = on, bits4-6 = brightness
//   0x68 <segs>  digit 1 segment bits
//   0x6A <segs>  digit 2
//   0x6C <segs>  digit 3
//   0x6E <segs>  digit 4
//
// Segment bit order and digit order are PANEL wiring, not chip behaviour, so both
// are runtime-configurable via /etc/fd655-clock.conf -- no recompile to re-map.

#define _GNU_SOURCE
#include <linux/gpio.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <signal.h>
#include <dirent.h>

/* ---------- configuration (overridable via /etc/fd655-clock.conf) ---------- */
static char  chip_label[64] = "300b000.pinctrl";
static unsigned scl_off = 261;          /* PI5  */
static unsigned sda_off = 266;          /* PI10 */
static unsigned brightness = 1;         /* 0..7 */
static int   colon = 1;                 /* blink the colon */
static unsigned colon_digit = 1;        /* which digit grid carries the colon DP */
/* segment bit positions for a,b,c,d,e,f,g. Default is the openvfd "T95" panel
 * map (a->3 b->4 c->5 d->0 e->1 f->2 g->6), which is what this chassis family
 * uses. If digits render as nonsense, this is the line to change. */
static int seg_bit[7] = { 3, 4, 5, 0, 1, 2, 6 };
/* digit grid order, left-to-right as the user sees it. 0=0x68 1=0x6A 2=0x6C 3=0x6E */
static int digit_order[4] = { 0, 1, 2, 3 };
/* FD6551: chip khong tra ACK, dia chi o so co the khac -> cau hinh duoc */
static int noack = 0;
static uint8_t addrs[5] = { 0x68, 0x6a, 0x6c, 0x6e, 0x00 };
static int naddr = 4;
static int ctrl_override = -1;      /* gia tri lenh 0x48 tu chon (FD6551: 0x01 sang, 0x0f vua) */
static int icon_addr = 0;           /* dia chi o bieu tuong (FD6551 box Z8 Pro: 0x6e) */
static int colon_bit = -1;          /* bit dau ':' trong o bieu tuong */
static int icons = 0;               /* cac bieu tuong luon sang (bitmask) */
static int lan_bit = -1, wifi_bit = -1, usb_bit = -1;   /* bieu tuong theo trang thai that */
static char lan_if[32] = "end0", wifi_if[32] = "wlan0";
static int read_str(const char *path, char *buf, int n)
{
    FILE *f = fopen(path, "r"); if (!f) return -1;
    int ok = fgets(buf, n, f) != NULL; fclose(f); return ok ? 0 : -1;
}
static uint8_t status_icons(void)
{
    static uint8_t cache = 0; static time_t last = 0;
    time_t now = time(NULL);
    if (now - last < 5 && last) return cache;
    last = now; cache = 0; char b[32], p[96];
    if (lan_bit >= 0) { snprintf(p, sizeof p, "/sys/class/net/%s/carrier", lan_if);
        if (!read_str(p, b, sizeof b) && b[0] == '1') cache |= (uint8_t)(1u << lan_bit); }
    if (wifi_bit >= 0) { snprintf(p, sizeof p, "/sys/class/net/%s/operstate", wifi_if);
        if (!read_str(p, b, sizeof b) && !strncmp(b, "up", 2)) cache |= (uint8_t)(1u << wifi_bit); }
    if (usb_bit >= 0) { DIR *d = opendir("/sys/block"); struct dirent *e;
        if (d) { while ((e = readdir(d))) if (!strncmp(e->d_name, "sd", 2)) { cache |= (uint8_t)(1u << usb_bit); break; }
                 closedir(d); } }
    return cache;
}

/* ---------- GPIO plumbing ---------- */
static int chipfd = -1, fscl = -1, fsda = -1;

#define IN_PU (GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_BIAS_PULL_UP)
#define OUT   (GPIO_V2_LINE_FLAG_OUTPUT)

static int req_line(unsigned off, unsigned long long flags, int val)
{
    struct gpio_v2_line_request r;
    memset(&r, 0, sizeof r);
    r.offsets[0] = off;
    r.num_lines  = 1;
    snprintf(r.consumer, sizeof r.consumer, "fd655-clock");
    r.config.flags = flags;
    if (flags & GPIO_V2_LINE_FLAG_OUTPUT) {
        r.config.num_attrs = 1;
        r.config.attrs[0].attr.id     = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
        r.config.attrs[0].attr.values = val ? 1ULL : 0ULL;
        r.config.attrs[0].mask        = 1ULL;
    }
    if (ioctl(chipfd, GPIO_V2_GET_LINE_IOCTL, &r) < 0) { perror("GET_LINE"); return -1; }
    return r.fd;
}
static void set_cfg(int fd, unsigned long long flags, int val)
{
    struct gpio_v2_line_config c;
    memset(&c, 0, sizeof c);
    c.flags = flags;
    if (flags & GPIO_V2_LINE_FLAG_OUTPUT) {
        c.num_attrs = 1;
        c.attrs[0].attr.id     = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
        c.attrs[0].attr.values = val ? 1ULL : 0ULL;
        c.attrs[0].mask        = 1ULL;
    }
    if (ioctl(fd, GPIO_V2_LINE_SET_CONFIG_IOCTL, &c) < 0) perror("SET_CONFIG");
}
static int rd(int fd)
{
    struct gpio_v2_line_values v; v.mask = 1; v.bits = 0;
    if (ioctl(fd, GPIO_V2_LINE_GET_VALUES_IOCTL, &v) < 0) return -1;
    return (int)(v.bits & 1);
}
static void wrv(int fd, int val)
{
    struct gpio_v2_line_values v; v.mask = 1; v.bits = val ? 1 : 0;
    ioctl(fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &v);
}

/* ---------- bit-banged 2-wire ---------- */
static void dly(void) { usleep(8); }
/* SDA is emulated open-drain by flipping direction: input+pull-up = released,
 * output-0 = driven low. Both halves were verified electrically on this board. */
static void SDA(int v) { if (v) set_cfg(fsda, IN_PU, 0); else set_cfg(fsda, OUT, 0); dly(); }
static void SCL(int v) { wrv(fscl, v); dly(); }
static void bus_start(void) { SDA(1); SCL(1); SDA(0); SCL(0); }
static void bus_stop(void)  { SDA(0); SCL(1); SDA(1); dly(); }
static int  bus_wr(uint8_t b)
{
    for (int i = 7; i >= 0; i--) { SDA((b >> i) & 1); SCL(1); SCL(0); }
    set_cfg(fsda, IN_PU, 0); dly();
    SCL(1);
    int ack = (rd(fsda) == 0);
    SCL(0);
    return ack;
}
static int cmd2(uint8_t a, uint8_t d)
{
    bus_start(); int k1 = bus_wr(a); int k2 = bus_wr(d); bus_stop();
    return k1 && k2;
}

/* ---------- 7-segment font ---------- */
/* bitmask per character in logical a..g order, remapped through seg_bit[] */
static const uint8_t font_abcdefg[] = {
    /*0*/ 0x3f, /*1*/ 0x06, /*2*/ 0x5b, /*3*/ 0x4f, /*4*/ 0x66,
    /*5*/ 0x6d, /*6*/ 0x7d, /*7*/ 0x07, /*8*/ 0x7f, /*9*/ 0x6f,
};
static uint8_t remap(uint8_t logical)
{
    uint8_t out = 0;
    for (int i = 0; i < 7; i++)
        if (logical & (1u << i)) out |= (uint8_t)(1u << seg_bit[i]);
    return out;
}

static volatile sig_atomic_t stop_flag = 0;
static void on_sig(int s) { (void)s; stop_flag = 1; }

static uint8_t ctrl_val(void) { return ctrl_override >= 0 ? (uint8_t)ctrl_override : (uint8_t)(0x01 | ((brightness & 7) << 4)); }
static void display_on(void)   { cmd2(0x48, ctrl_val()); }
static void display_off(void)  { cmd2(0x48, 0x00); }

/* write 4 characters; dp_mask selects which grids get the decimal-point/colon bit */
static void show(const char *txt, int dp_on)
{
    for (int pos = 0; pos < 4; pos++) {
        char c = txt[pos];
        uint8_t bits = 0;
        if (c >= '0' && c <= '9') bits = remap(font_abcdefg[c - '0']);
        else if (c == ' ')        bits = 0;
        else                      bits = remap(0x40);          /* '-' as fallback */
        if (!icon_addr && dp_on && colon && pos == (int)colon_digit) bits |= 0x80;  /* DP = seg 7 */
        cmd2(addrs[digit_order[pos]], bits);
    }
    if (icon_addr) {
        uint8_t ic = (uint8_t)icons | status_icons();
        if (colon && colon_bit >= 0 && dp_on) ic |= (uint8_t)(1u << colon_bit);
        cmd2((uint8_t)icon_addr, ic);
    }
}

/* ---------- config file ---------- */
static void load_conf(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *p = line; while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || !*p) continue;
        char key[64]; char val[160];
        if (sscanf(p, "%63[^= ] = %159[^\n]", key, val) != 2 &&
            sscanf(p, "%63[^=]=%159[^\n]", key, val) != 2) continue;
        if      (!strcmp(key, "chip"))        snprintf(chip_label, sizeof chip_label, "%s", val);
        else if (!strcmp(key, "scl"))         scl_off    = strtoul(val, 0, 0);
        else if (!strcmp(key, "sda"))         sda_off    = strtoul(val, 0, 0);
        else if (!strcmp(key, "brightness"))  brightness = strtoul(val, 0, 0);
        else if (!strcmp(key, "colon"))       colon      = (int)strtoul(val, 0, 0);
        else if (!strcmp(key, "colon_digit")) colon_digit= strtoul(val, 0, 0);
        else if (!strcmp(key, "seg_bits"))
            sscanf(val, "%d %d %d %d %d %d %d", &seg_bit[0], &seg_bit[1], &seg_bit[2],
                   &seg_bit[3], &seg_bit[4], &seg_bit[5], &seg_bit[6]);
        else if (!strcmp(key, "ctrl"))        ctrl_override = (int)strtoul(val, 0, 16);
        else if (!strcmp(key, "icon_addr"))   icon_addr = (int)strtoul(val, 0, 16);
        else if (!strcmp(key, "colon_bit"))   colon_bit = (int)strtol(val, 0, 0);
        else if (!strcmp(key, "icons"))       icons = (int)strtoul(val, 0, 16);
        else if (!strcmp(key, "lan_bit"))     lan_bit = (int)strtol(val, 0, 0);
        else if (!strcmp(key, "wifi_bit"))    wifi_bit = (int)strtol(val, 0, 0);
        else if (!strcmp(key, "usb_bit"))     usb_bit = (int)strtol(val, 0, 0);
        else if (!strcmp(key, "lan_if"))      sscanf(val, "%31s", lan_if);
        else if (!strcmp(key, "wifi_if"))     sscanf(val, "%31s", wifi_if);
        else if (!strcmp(key, "noack"))       noack = (int)strtoul(val, 0, 0);
        else if (!strcmp(key, "addrs")) {
            unsigned a[5] = {0}; int k = sscanf(val, "%x %x %x %x %x", &a[0], &a[1], &a[2], &a[3], &a[4]);
            if (k >= 4) { naddr = k; for (int i = 0; i < k; i++) addrs[i] = (uint8_t)a[i]; }
        }
        else if (!strcmp(key, "digit_order"))
            sscanf(val, "%d %d %d %d", &digit_order[0], &digit_order[1],
                   &digit_order[2], &digit_order[3]);
    }
    fclose(f);
}

/* resolve /dev/gpiochipN by chip LABEL -- the numeric index depends on probe
 * order and is not stable across boots, the label is. */
static int open_chip_by_label(const char *label)
{
    DIR *d = opendir("/dev");
    if (!d) return -1;
    struct dirent *e;
    int fd = -1;
    while ((e = readdir(d))) {
        if (strncmp(e->d_name, "gpiochip", 8)) continue;
        char path[128];
        snprintf(path, sizeof path, "/dev/%s", e->d_name);
        int t = open(path, O_RDWR);
        if (t < 0) continue;
        struct gpiochip_info gi;
        memset(&gi, 0, sizeof gi);
        if (ioctl(t, GPIO_GET_CHIPINFO_IOCTL, &gi) == 0 && !strcmp(gi.label, label)) {
            fprintf(stderr, "fd655-clock: using %s (label %s)\n", path, gi.label);
            fd = t; break;
        }
        close(t);
    }
    closedir(d);
    return fd;
}

int main(int argc, char **argv)
{
    const char *conf = "/etc/fd655-clock.conf";
    const char *once = NULL;
    int selftest = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-c") && i + 1 < argc)      conf = argv[++i];
        else if (!strcmp(argv[i], "-t") && i + 1 < argc) once = argv[++i];
        else if (!strcmp(argv[i], "--selftest"))          selftest = 1;
    }
    load_conf(conf);

    chipfd = open_chip_by_label(chip_label);
    if (chipfd < 0) { fprintf(stderr, "fd655-clock: no gpiochip labelled '%s'\n", chip_label); return 1; }

    signal(SIGINT, on_sig); signal(SIGTERM, on_sig);

    fscl = req_line(scl_off, OUT, 1);
    fsda = req_line(sda_off, IN_PU, 0);
    if (fscl < 0 || fsda < 0) return 1;

    if (rd(fsda) != 1)
        fprintf(stderr, "fd655-clock: WARNING idle SDA reads low -- check wiring/pins\n");
    if (!cmd2(0x48, ctrl_val()) && !noack) {
        fprintf(stderr, "fd655-clock: display did not ACK on scl=%u sda=%u\n", scl_off, sda_off);
        return 1;
    }

    if (selftest) {
        /* walk one segment bit at a time across all grids so the panel wiring
         * can be read off by eye */
        for (int g = 0; g < naddr; g++) {
            fprintf(stderr, "selftest: chi bat o so dia chi 0x%02x (thu tu %d)\n", addrs[g], g);
            for (int h = 0; h < naddr; h++) cmd2(addrs[h], h == g ? 0xff : 0x00);
            sleep(2);
        }
        for (int b = 0; b < 8; b++) {
            fprintf(stderr, "selftest: segment bit %d\n", b);
            for (int g = 0; g < naddr; g++) cmd2(addrs[g], (uint8_t)(1u << b));
            sleep(2);
        }
        if (icon_addr) {
            for (int g = 0; g < naddr; g++) cmd2(addrs[g], 0);
            for (int b = 0; b < 8; b++) {
                fprintf(stderr, "selftest: bieu tuong bit %d (dia chi 0x%02x)\n", b, icon_addr);
                cmd2((uint8_t)icon_addr, (uint8_t)(1u << b));
                sleep(2);
            }
            cmd2((uint8_t)icon_addr, 0);
        }
        show("8888", 1);
        return 0;
    }
    if (once) { char buf[5] = "    "; for (int i = 0; i < 4 && once[i]; i++) buf[i] = once[i]; show(buf, 1); return 0; }

    /* clock loop: repaint at the top of every minute, blink colon each second */
    int blink = 0;
    while (!stop_flag) {
        time_t now = time(NULL);
        struct tm tm; localtime_r(&now, &tm);
        char buf[5];
        snprintf(buf, sizeof buf, "%02d%02d", tm.tm_hour, tm.tm_min);
        show(buf, blink);
        blink = !blink;
        /* wake at the next second boundary so the colon blinks at 1Hz and the
         * digits land within a second of the minute rollover */
        struct timespec ts = { .tv_sec = 0, .tv_nsec = 500000000L };
        nanosleep(&ts, NULL);
    }
    display_off();
    return 0;
}
