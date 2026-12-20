/* ==================== KONSOL BLOGU (DEGISTIRMEYIN) ====================

 * ===================================================================== */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <io.h>
#include <fcntl.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/time.h>
#endif

enum { TUS_YOK = -1, TUS_ENTER = 1000, TUS_ESC, TUS_SIL,
       TUS_YUKARI, TUS_ASAGI, TUS_SOL, TUS_SAG };
enum { TEMA_KOYU, TEMA_ACIK };
enum { RENK_NORMAL, RENK_KIRMIZI, RENK_YESIL, RENK_SARI,
       RENK_MAVI, RENK_MOR, RENK_CAMGOBEGI, RENK_BEYAZ, RENK_GRI,
       RENK_SIYAH, RENK_LACIVERT, RENK_KOYU_YESIL, RENK_KOYU_KIRMIZI, RENK_ACIK_GRI,
       RENK_CERCEVE, RENK_BASLIK, RENK_GOLGE, RENK_SINIR,
       ZEMIN_A, ZEMIN_B, ZEMIN_C, ZEMIN_D, ZEMIN_E, ZEMIN_F,
       ZEMIN_G, ZEMIN_H, ZEMIN_I, ZEMIN_J, ZEMIN_K, RENK_SAYISI };

struct konsol_durumu {
    int basladi, giris_tty, cikis_tty, kayit_fd, bekleyen, yazi, arka, ters, vt, tema;
#ifdef _WIN32
    WORD ilk_nitelik;
    UINT ilk_kod_sayfasi;
    DWORD ilk_kip;
    int kip_alindi;
#else
    struct termios eski;
#endif
};

struct konsol_durumu *konsol_d(void)
{
    static struct konsol_durumu d;
    return &d;
}

int konsol_ton(int tema, int zemin, int r)
{
    static const unsigned char koyu[2][RENK_SAYISI] = {
        { 252, 196, 46, 226, 39, 201, 51, 231, 245,
          16, 17, 22, 124, 245, 74, 229, 136, 16,
          224, 222, 229, 158, 153, 225, 219, 150, 116, 187, 195 },
        { 234, 52, 22, 58, 17, 53, 23, 231, 239,
          16, 17, 22, 124, 245, 74, 229, 136, 244,
          224, 222, 229, 158, 153, 225, 219, 150, 116, 187, 195 } };
    static const unsigned char acik[2][RENK_SAYISI] = {
        { 16, 196, 46, 226, 39, 201, 51, 231, 242,
          16, 17, 22, 124, 245, 25, 94, 137, 16,
          224, 222, 229, 158, 153, 225, 219, 150, 116, 187, 195 },
        { 231, 52, 22, 58, 17, 53, 23, 231, 239,
          16, 17, 22, 124, 245, 25, 94, 137, 231,
          224, 222, 229, 158, 153, 225, 219, 150, 116, 187, 195 } };
    if (r < 0 || r >= RENK_SAYISI) r = RENK_NORMAL;
    return tema == TEMA_ACIK ? acik[zemin ? 1 : 0][r] : koyu[zemin ? 1 : 0][r];
}

#ifdef _WIN32
void konsol_nitelik(void)
{
    static const WORD on[2][RENK_SAYISI] = {
        { 7, 12, 10, 14, 9, 13, 11, 15, 8, 0, 1, 2, 4, 8, 11, 14, 6, 0,
          12, 14, 14, 10, 11, 13, 13, 10, 11, 7, 15 },
        { 0, 12, 10, 14, 9, 13, 11, 15, 8, 0, 1, 2, 4, 8, 1, 6, 8, 0,
          12, 14, 14, 10, 11, 13, 13, 10, 11, 7, 15 } };
    static const WORD arka[2][RENK_SAYISI] = {
        { 0, 4, 2, 6, 1, 5, 3, 15, 8, 0, 1, 2, 4, 8, 11, 14, 6, 8,
          12, 14, 14, 10, 11, 13, 13, 10, 11, 7, 15 },
        { 15, 4, 2, 6, 1, 5, 3, 15, 8, 0, 1, 2, 4, 8, 1, 6, 8, 15,
          12, 14, 14, 10, 11, 13, 13, 10, 11, 7, 15 } };
    struct konsol_durumu *d = konsol_d();
    WORD n = (WORD)(on[d->tema][d->yazi] | (arka[d->tema][d->arka] << 4));
    if (d->ters) n = (WORD)(((n & 15) << 4) | ((n >> 4) & 15));
    fflush(stdout);
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), n);
}
#endif

void renk(int r)
{
    static const unsigned char kalin[RENK_SAYISI] = { 0, 1, 1, 1, 1, 1, 1, 1, 0,
                                                     1, 1, 1, 1, 0, 0, 1 };
    struct konsol_durumu *d = konsol_d();
    if (r < RENK_NORMAL || r >= RENK_SAYISI) r = RENK_NORMAL;
    d->yazi = r;
    if (!d->cikis_tty) return;
#ifdef _WIN32
    if (!d->vt) { konsol_nitelik(); return; }
#endif
    printf("\033[%d;38;5;%dm", kalin[r] ? 1 : 22, konsol_ton(d->tema, 0, r));
}

void ters_renk(int acik)
{
    struct konsol_durumu *d = konsol_d();
    d->ters = acik ? 1 : 0;
    if (!d->cikis_tty) return;
#ifdef _WIN32
    if (!d->vt) { konsol_nitelik(); return; }
#endif
    fputs(acik ? "\033[7m" : "\033[27m", stdout);
}

void arka_renk(int r)
{
    struct konsol_durumu *d = konsol_d();
    if (r < RENK_NORMAL || r >= RENK_SAYISI) r = RENK_NORMAL;
    d->arka = r;
    if (!d->cikis_tty) return;
#ifdef _WIN32
    if (!d->vt) { konsol_nitelik(); return; }
#endif
    printf("\033[48;5;%dm", konsol_ton(d->tema, 1, r));
}

void bolge_zemini(char b)
{
    if (b >= 'a' && b <= 'k') arka_renk(ZEMIN_A + (b - 'a'));
    else arka_renk(RENK_NORMAL);
}

void tema_sec(int t)
{
    struct konsol_durumu *d = konsol_d();
    d->tema = (t == TEMA_ACIK) ? TEMA_ACIK : TEMA_KOYU;
    renk(RENK_NORMAL);
    arka_renk(RENK_NORMAL);
}

int konsol_boyut(int *sutun, int *satir)
{
    struct konsol_durumu *d = konsol_d();
    *sutun = 0;
    *satir = 0;
    if (!d->cikis_tty) return 0;
#ifdef _WIN32
    {
        CONSOLE_SCREEN_BUFFER_INFO b;
        if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &b)) return 0;
        *sutun = b.srWindow.Right - b.srWindow.Left + 1;
        *satir = b.srWindow.Bottom - b.srWindow.Top + 1;
    }
#else
    {
        struct winsize w;
        if (ioctl(1, TIOCGWINSZ, &w) != 0 || w.ws_col == 0) return 0;
        *sutun = w.ws_col;
        *satir = w.ws_row;
    }
#endif
    return 1;
}

void bekle(int ms)
{
    struct konsol_durumu *d = konsol_d();
    if (!d->cikis_tty || ms <= 0) return;
    fflush(stdout);
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    {
        struct timespec t;
        t.tv_sec = ms / 1000;
        t.tv_nsec = (long)(ms % 1000) * 1000000L;
        nanosleep(&t, NULL);
    }
#endif
}

void imlec_goster(int acik)
{
    struct konsol_durumu *d = konsol_d();
    if (!d->cikis_tty) return;
#ifdef _WIN32
    if (!d->vt) {
        CONSOLE_CURSOR_INFO ci;
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        fflush(stdout);
        if (GetConsoleCursorInfo(h, &ci)) {
            ci.bVisible = acik ? TRUE : FALSE;
            SetConsoleCursorInfo(h, &ci);
        }
        return;
    }
#endif
    fputs(acik ? "\033[?25h" : "\033[?25l", stdout);
}

void gotoxy(int x, int y)
{
    struct konsol_durumu *d = konsol_d();
    if (!d->cikis_tty) return;
    if (x < 1) x = 1;
    if (y < 1) y = 1;
#ifdef _WIN32
    if (!d->vt) {
        COORD k;
        k.X = (SHORT)(x - 1);
        k.Y = (SHORT)(y - 1);
        fflush(stdout);
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), k);
        return;
    }
#endif
    printf("\033[%d;%dH", y, x);
}

void clrscr(void)
{
    struct konsol_durumu *d = konsol_d();
    if (!d->cikis_tty) return;
    d->ters = 0;
#ifdef _WIN32
    if (!d->vt) {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO b;
        DWORD n, yazilan;
        COORD k = { 0, 0 };
        d->yazi = RENK_NORMAL;
        d->arka = RENK_NORMAL;
        konsol_nitelik();
        if (GetConsoleScreenBufferInfo(h, &b)) {
            n = (DWORD)b.dwSize.X * (DWORD)b.dwSize.Y;
            FillConsoleOutputCharacterA(h, ' ', n, k, &yazilan);
            FillConsoleOutputAttribute(h, b.wAttributes, n, k, &yazilan);
        }
        SetConsoleCursorPosition(h, k);
        return;
    }
#endif
    fputs("\033[0m", stdout);
    renk(RENK_NORMAL);
    arka_renk(RENK_NORMAL);
    fputs("\033[2J\033[H", stdout);
}

void konsol_bitir(void)
{
    struct konsol_durumu *d = konsol_d();
    if (!d->basladi) return;
    if (d->cikis_tty) {
        renk(RENK_NORMAL);
        ters_renk(0);
        arka_renk(RENK_NORMAL);
        imlec_goster(1);
        if (d->vt) printf("\033[0m\033[2J\033[H");
    }
    fflush(stdout);
#ifdef _WIN32
    if (d->kayit_fd >= 0) { _dup2(d->kayit_fd, 1); _close(d->kayit_fd); }
    if (d->cikis_tty) {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(h, d->ilk_nitelik);
        if (!d->vt) {
            CONSOLE_SCREEN_BUFFER_INFO b;
            DWORD n, yazilan;
            COORD k = { 0, 0 };
            if (GetConsoleScreenBufferInfo(h, &b)) {
                n = (DWORD)b.dwSize.X * (DWORD)b.dwSize.Y;
                FillConsoleOutputCharacterA(h, ' ', n, k, &yazilan);
                FillConsoleOutputAttribute(h, d->ilk_nitelik, n, k, &yazilan);
            }
            SetConsoleCursorPosition(h, k);
        }
        SetConsoleOutputCP(d->ilk_kod_sayfasi);
        if (d->kip_alindi) SetConsoleMode(h, d->ilk_kip);
    }
#else
    if (d->kayit_fd >= 0) { dup2(d->kayit_fd, 1); close(d->kayit_fd); }
    if (d->giris_tty) tcsetattr(0, TCSANOW, &d->eski);
#endif
    d->kayit_fd = -1;
    d->cikis_tty = 0;
    d->vt = 0;
    d->basladi = 0;
}

void konsol_baslat(void)
{
    struct konsol_durumu *d = konsol_d();
    int bos;
    if (d->basladi) return;
    d->basladi = 1;
    d->kayit_fd = -1;
    d->bekleyen = -1;
    d->vt = 0;
#ifdef _WIN32
    d->giris_tty = _isatty(_fileno(stdin)) ? 1 : 0;
    d->cikis_tty = _isatty(_fileno(stdout)) ? 1 : 0;
    d->kip_alindi = 0;
    if (d->cikis_tty) {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO b;
        d->ilk_nitelik = 7;
        if (GetConsoleScreenBufferInfo(h, &b))
            d->ilk_nitelik = b.wAttributes;
        d->ilk_kod_sayfasi = GetConsoleOutputCP();
        SetConsoleOutputCP(CP_UTF8);
        if (GetConsoleMode(h, &d->ilk_kip)) {
            d->kip_alindi = 1;
            if (SetConsoleMode(h, d->ilk_kip | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) d->vt = 1;
        }
    } else {
        fflush(stdout);
        d->kayit_fd = _dup(1);
        bos = _open("NUL", _O_WRONLY);
        if (bos >= 0) { _dup2(bos, 1); _close(bos); }
    }
    if (!d->giris_tty) _setmode(_fileno(stdin), _O_BINARY);
#else
    d->giris_tty = isatty(0) ? 1 : 0;
    d->cikis_tty = isatty(1) ? 1 : 0;
    d->vt = d->cikis_tty;
    if (d->giris_tty) {
        struct termios t;
        tcgetattr(0, &d->eski);
        t = d->eski;
        t.c_lflag &= ~(tcflag_t)(ICANON | ECHO | ISIG);
        t.c_iflag &= ~(tcflag_t)(ICRNL | IXON);
        t.c_cc[VMIN] = 1;
        t.c_cc[VTIME] = 0;
        tcsetattr(0, TCSANOW, &t);
    }
    if (!d->cikis_tty) {
        fflush(stdout);
        d->kayit_fd = dup(1);
        bos = open("/dev/null", O_WRONLY);
        if (bos >= 0) { dup2(bos, 1); close(bos); }
    }
#endif
    atexit(konsol_bitir);
    d->tema = TEMA_KOYU;
    d->yazi = RENK_NORMAL;
    d->ters = 0;
    d->arka = RENK_NORMAL;
}

int konsol_bayt(int bekle_ms)
{
    struct konsol_durumu *d = konsol_d();
    unsigned char c;
    if (d->bekleyen >= 0) {
        int b = d->bekleyen;
        d->bekleyen = -1;
        return b;
    }
#ifndef _WIN32
    if (d->giris_tty) {
        if (bekle_ms >= 0) {
            fd_set k;
            struct timeval z;
            FD_ZERO(&k);
            FD_SET(0, &k);
            z.tv_sec = 0;
            z.tv_usec = bekle_ms * 1000;
            if (select(1, &k, NULL, NULL, &z) <= 0) return -1;
        }
        return read(0, &c, 1) == 1 ? (int)c : -1;
    }
#endif
    (void)bekle_ms;
    {
        int g = getchar();
        if (g == EOF) return -1;
        c = (unsigned char)g;
    }
    return (int)c;
}

int tus_al(void)
{
    struct konsol_durumu *d = konsol_d();
    int c, c2, c3;
    fflush(stdout);
    for (;;) {
#ifdef _WIN32
        if (d->giris_tty) {
            c = _getch();
            if (c == 0 || c == 224) {
                c2 = _getch();
                if (c2 == 72) return TUS_YUKARI;
                if (c2 == 80) return TUS_ASAGI;
                if (c2 == 75) return TUS_SOL;
                if (c2 == 77) return TUS_SAG;
                if (c2 == 83) return TUS_SIL;
                continue;
            }
            if (c == 27 || c == 3) return TUS_ESC;
            if (c == '\r' || c == '\n') return TUS_ENTER;
            if (c == 8) return TUS_SIL;
            return c;
        }
#endif
        c = konsol_bayt(-1);
        if (c < 0) return TUS_YOK;
        if (c == 3) return TUS_ESC;
        if (c == 27) {
            c2 = konsol_bayt(d->giris_tty ? 60 : -1);
            if (c2 != '[' && c2 != 'O') {
                if (c2 >= 0) d->bekleyen = c2;
                return TUS_ESC;
            }
            {
                int ilk = 0, ilkte = 1;
                c3 = konsol_bayt(d->giris_tty ? 60 : -1);
                while (c3 >= 0 && (c3 < 0x40 || c3 > 0x7E)) {
                    if (c3 >= '0' && c3 <= '9' && ilkte) ilk = ilk * 10 + (c3 - '0');
                    else ilkte = 0;
                    c3 = konsol_bayt(d->giris_tty ? 60 : -1);
                }
                if (c3 == 'A') return TUS_YUKARI;
                if (c3 == 'B') return TUS_ASAGI;
                if (c3 == 'C') return TUS_SAG;
                if (c3 == 'D') return TUS_SOL;
                if (c3 == '~' && ilk == 3) return TUS_SIL;
            }
            continue;
        }
        if (c == '\r') {
            if (!d->giris_tty) {
                c2 = konsol_bayt(-1);
                if (c2 >= 0 && c2 != '\n') d->bekleyen = c2;
            }
            return TUS_ENTER;
        }
        if (c == '\n') return TUS_ENTER;
        if (c == 8 || c == 127) return TUS_SIL;
        return c;
    }
}
/* ========================= KONSOL BLOGU SONU ============================= */

#include <stdio.h>
#include <string.h>

#define BOYUT 11
#define HUCRE_SAYISI 121
#define OGRENCI_AD_SOYAD "Eda Nur Yenidogan"
#define OGRENCI_NO "1030511394"

/* Zorluk seviyeleri: kolaylik arayanlar, orta kararlar ve "ben hayatimi zorlastirmayi severim" diyenler */
enum Seviye {
    SEV_KOLAY = 0,
    SEV_ORTA = 1,
    SEV_ZOR = 2
};

/* Hucrenin kimlik karti: bos, bastan verilen, oyuncunun yazdigi ya da ipucuyla gelen */
enum HucreTur {
    H_BOS = 0,
    H_VERILEN = 1,
    H_OYUNCU = 2,
    H_IPUCU = 3
};

/* Her seyi tek bir kutuda topladik ki global degisken dedikodusu cikmasin */
struct OyunKutusu {
    unsigned long rng;
    int seviye;
    int tema_secimi;
    unsigned long tohum;
    int tohum_girildi;
    char tohum_yazi[16];
    int tohum_uzunluk;
    int oyun_basladi;
    int tamamlandi;
    int hamle;
    int ipucu_kullanilan;
    int ipucu_hak;
    int hatali;
    int imlec_r;
    int imlec_c;
    char bolge[BOYUT][BOYUT];
    char cozum[BOYUT][BOYUT];
    char baslangic[BOYUT][BOYUT];
    char tahta[BOYUT][BOYUT];
    int tur[BOYUT][BOYUT];
    char mesaj[100];
};

/* --- 5.1 Rastgele Sayi Ureteci (rand() kankamiz bu odevde izinli degil) --- */
static unsigned long rs_sonraki(unsigned long *d) {
    /* 32-bit xorshift; sonuc her zaman 32 bitte tutuluyor */
    unsigned long x = *d;
    x ^= (x << 13) & 0xFFFFFFFFUL;
    x ^= x >> 17;
    x ^= (x << 5) & 0xFFFFFFFFUL;
    *d = x;
    return x;
}

static int rastgele(unsigned long *d, int n) {
    /* 0 ile n-1 arasindan kura cekiyoruz */
    if (n <= 0) {
        return 0;
    }
    return (int)(rs_sonraki(d) % (unsigned long)n);
}

static void rs_baslat(unsigned long *d, unsigned long tohum) {
    /* Tohumu ekiyoruz, ilk 16 adimi isinma turu gibi geciyoruz */
    int i;
    *d = (tohum * 0x5BD1E995UL) & 0xFFFFFFFFUL;
    if (*d == 0UL) {
        *d = 1UL;
    }
    for (i = 0; i < 16; i++) {
        (void)rs_sonraki(d);
    }
}

static void karistir(int *a, int n, unsigned long *d) {
    /* Fisher-Yates karistirmasi: desteyi iyice harmanlayalim */
    int i, j, t;
    for (i = n - 1; i > 0; i--) {
        j = rastgele(d, i + 1);
        t = a[i];
        a[i] = a[j];
        a[j] = t;
    }
}

/* --- Bolge ve Cozum Uretimi (Ozyinelemeli) --- */
static int bolge_hucre_sayisi(const char bolge[BOYUT][BOYUT], char etiket) {
    /* Bu harften kac tane var bir sayalim */
    int r, c, say = 0;
    for (r = 0; r < BOYUT; r++) {
        for (c = 0; c < BOYUT; c++) {
            if (bolge[r][c] == etiket) {
                say++;
            }
        }
    }
    return say;
}

static int bolge_bitisik_mi(const char bolge[BOYUT][BOYUT], char etiket) {
    /* Kopru atmis kopuk parca kalmasin; BFS ile hepsine yuruyerek ulasabiliyor muyuz bakalim */
    int ziyaret[BOYUT][BOYUT];
    int kr[HUCRE_SAYISI], kc[HUCRE_SAYISI];
    int bas = 0, son = 0, r, c, toplam = 0;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (r = 0; r < BOYUT; r++) {
        for (c = 0; c < BOYUT; c++) {
            ziyaret[r][c] = 0;
            if (bolge[r][c] == etiket) {
                toplam++;
                if (son == 0) {
                    kr[son] = r;
                    kc[son] = c;
                    son++;
                    ziyaret[r][c] = 1;
                }
            }
        }
    }
    if (toplam != BOYUT) {
        return 0;
    }
    while (bas < son) {
        int cr = kr[bas];
        int cc = kc[bas];
        int k;
        bas++;
        for (k = 0; k < 4; k++) {
            int nr = cr + dr[k];
            int nc = cc + dc[k];
            if (nr >= 0 && nr < BOYUT && nc >= 0 && nc < BOYUT) {
                if (!ziyaret[nr][nc] && bolge[nr][nc] == etiket) {
                    ziyaret[nr][nc] = 1;
                    kr[son] = nr;
                    kc[son] = nc;
                    son++;
                }
            }
        }
    }
    return (son == toplam) ? 1 : 0;
}

static int bolgeleri_olustur(struct OyunKutusu *o) {
    /* 11 kafadar bolgeyi komsuluktan komsuluga buyutup tam 11 hucrede durduruyoruz */
    int deneme;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (deneme = 0; deneme < 300; deneme++) {
        int r, c, b, tamam = 1;
        for (r = 0; r < BOYUT; r++) {
            for (c = 0; c < BOYUT; c++) {
                o->bolge[r][c] = '.';
            }
        }
        for (b = 0; b < BOYUT; b++) {
            char etiket = (char)('a' + b);
            int bas_r = -1, bas_c = -1, say = 0;
            for (r = 0; r < BOYUT && bas_r == -1; r++) {
                for (c = 0; c < BOYUT; c++) {
                    if (o->bolge[r][c] == '.') {
                        bas_r = r;
                        bas_c = c;
                        break;
                    }
                }
            }
            if (bas_r == -1) {
                tamam = 0;
                break;
            }
            o->bolge[bas_r][bas_c] = etiket;
            say = 1;
            while (say < BOYUT) {
                int ar[HUCRE_SAYISI], ac[HUCRE_SAYISI], a_say = 0;
                for (r = 0; r < BOYUT; r++) {
                    for (c = 0; c < BOYUT; c++) {
                        if (o->bolge[r][c] == '.') {
                            int k, komsu = 0;
                            for (k = 0; k < 4; k++) {
                                int nr = r + dr[k];
                                int nc = c + dc[k];
                                if (nr >= 0 && nr < BOYUT && nc >= 0 && nc < BOYUT) {
                                    if (o->bolge[nr][nc] == etiket) {
                                        komsu = 1;
                                    }
                                }
                            }
                            if (komsu) {
                                ar[a_say] = r;
                                ac[a_say] = c;
                                a_say++;
                            }
                        }
                    }
                }
                if (a_say == 0) {
                    tamam = 0;
                    break;
                }
                {
                    int sec = rastgele(&o->rng, a_say);
                    o->bolge[ar[sec]][ac[sec]] = etiket;
                    say++;
  