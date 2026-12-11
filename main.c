/*
 * =====================================================================
 *  ISIL DENEY LABORATUVARI SİMÜLASYONU
 *  Algoritmalar ve Programlama - Proje Ödevi (2026-2027 Güz Dönemi)
 * ---------------------------------------------------------------------
 *  Sekiz malzeme (Alüminyum, Bakır, Demir, Gümüş, Altın, Kurşun,
 *  Titanyum, Cam) üzerinde dokuz farklı ısıl deneyi konsolda simüle
 *  eder. Tüm birimler SI'dır (kg, m, s, J, W, K).
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <float.h>

#ifdef _WIN32
#include <windows.h>   /* Windows konsolunda Türkçe karakterler için */
#endif

/* ----------------------------- SABİTLER ----------------------------- */

#define MALZEME_SAYISI  8
#define DENEY_SAYISI    9
#define C_SU            4186.0   /* Suyun özgül ısısı (J/kg·K) */
#define TAMPON_BOYUTU   256      /* Klavyeden okunan satır için tampon */
#define AD_GENISLIGI    10       /* Malzeme adı sütununun genişliği */

/* --------------------- MALZEME VERİLERİ (Bölüm 2.0) --------------------
 * Aynı indis her dizide aynı malzemeyi gösterir: 0 = Alüminyum ... 7 = Cam
 */
static const char *malzemeler[MALZEME_SAYISI] = {
    "Alüminyum", "Bakır", "Demir", "Gümüş",
    "Altın", "Kurşun", "Titanyum", "Cam"};

/* Özgül ısı c (J/kg·K) */
static const double ozgulIsi[MALZEME_SAYISI] = {
    900.0, 385.0, 450.0, 235.0, 129.0, 128.0, 523.0, 840.0};

/* Özkütle ρ (kg/m³) */
static const double ozkutle[MALZEME_SAYISI] = {
    2700.0, 8960.0, 7870.0, 10490.0, 19300.0, 11340.0, 4510.0, 2500.0};

/* Boyca uzama katsayısı α (1/K) */
static const double uzamaKatsayisi[MALZEME_SAYISI] = {
    23e-6, 17e-6, 12e-6, 19e-6, 14e-6, 29e-6, 8.6e-6, 9e-6};

/* Isı iletkenliği k (W/m·K) */
static const double isiIletkenligi[MALZEME_SAYISI] = {
    237.0, 401.0, 80.0, 429.0, 318.0, 35.0, 22.0, 1.0};

/* Menüde ve oturum özetinde kullanılan deney adları */
static const char *deneyAdlari[DENEY_SAYISI] = {
    "Isı Miktarı Deneyi",
    "Sıcaklık Değişimi Deneyi",
    "Kütle Ölçüm Deneyi",
    "Isı Sığası Deneyi",
    "Boyca Uzama Deneyi",
    "Hacimce Genleşme Deneyi",
    "Isı İletimi Deneyi",
    "Isıtıcı Süresi Deneyi",
    "Isıl Denge (Kalorimetre) Deneyi"
};

/* Oturum boyunca tutanak başlığında kullanılan mühendis bilgileri */
static char muhendisAdi[TAMPON_BOYUTU];
static char sicilNo[TAMPON_BOYUTU];


/* =====================================================================
 *  1) GİRDİ YARDIMCI FONKSİYONLARI
 * ===================================================================== */

/* Programı EOF (Ctrl+D / Ctrl+Z) durumunda düzgün kapatır. */
static void girisSonlandi(void)
{
    printf("\n\nGiriş akışı sonlandı, program kapatılıyor.\n");
    exit(0);
}

/* Bir satır okur, sondaki '\n' ve '\r' karakterlerini siler.
 * Satır tampondan uzunsa kalan karakterler atılır. */
static void satirOku(char *tampon, int boyut)
{
    char *p;

    if (fgets(tampon, boyut, stdin) == NULL) {
        girisSonlandi();
    }

    if (strchr(tampon, '\n') == NULL) {          /* satır sığmadıysa */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* tamponun kalanını boşalt */
        }
    }

    p = tampon;                                    /* pointer ile gez */
    while (*p != '\0' && *p != '\n' && *p != '\r') {
        p++;
    }
    *p = '\0';
}

/* Türkçe klavyede alışkanlıkla yazılan "1,5" girişini "1.5" yapar. */
static void virgulNoktayaCevir(char *s)
{
    while (*s != '\0') {
        if (*s == ',') {
            *s = '.';
        }
        s++;
    }
}

/* Geçerli bir ondalık sayı girilene kadar kullanıcıdan değer ister.
 * Harf, boş satır, "12abc" gibi girişler reddedilir. */
static double sayiOku(const char *mesaj)
{
    char tampon[TAMPON_BOYUTU];
    char *son;
    double deger;

    for (;;) {
        printf("%s", mesaj);
        fflush(stdout);

        satirOku(tampon, TAMPON_BOYUTU);
        virgulNoktayaCevir(tampon);

        errno = 0;
        deger = strtod(tampon, &son);

        while (*son == ' ' || *son == '\t') {     /* sondaki boşlukları atla */
            son++;
        }

        if (son != tampon && *son == '\0' && errno == 0 &&
            deger <= DBL_MAX && deger >= -DBL_MAX) {   /* inf / nan reddi */
            return deger + 0.0;                   /* -0.0 değerini 0.0 yapar */
        }
        printf("  ! Uyarı: Lütfen geçerli bir sayı giriniz (örn. 2.5).\n");
    }
}

/* Negatif olamayacak büyüklükleri (kütle, uzunluk, alan, hacim, kalınlık,
 * güç) okur. Negatif değer TERNARY OPERATÖR ile mutlak değere çevrilir;
 * proje kuralı gereği burada if, abs veya fabs kullanılmaz. */
static double negatifOlmayanOku(const char *mesaj, const char *buyukluk)
{
    double x = sayiOku(mesaj);

    /* Uyarı da ternary ile basılır: x < 0 ise printf çalışır, değilse 0. */
    (void)((x < 0) ? printf("  ! Uyarı: %s negatif olamaz; mutlak değeri "
                            "(%g) kullanılacak.\n", buyukluk, -x)
                   : 0);

    x = (x < 0) ? -x : x;                         /* mutlak değer */
    return x;
}

/* Paydada kullanılan büyüklükler (Deney 2'de m, Deney 7'de d, Deney 8'de P)
 * için: önce mutlak değer alınır, sıfır girilirse uyarı verilip yeniden
 * istenir. Böylece program sıfıra bölmeden dolayı hatalı sonuç üretmez. */
static double sifirOlmayanOku(const char *mesaj, const char *buyukluk)
{
    double x;

    for (;;) {
        x = negatifOlmayanOku(mesaj, buyukluk);
        if (x != 0.0) {
            return x;
        }
        printf("  ! Uyarı: %s sıfır olamaz (sıfıra bölme oluşur). "
               "Lütfen yeniden giriniz.\n", buyukluk);
    }
}

/* Boş olmayan bir metin (ad, sicil no) okur. */
static void metinOku(const char *mesaj, char *hedef, int boyut)
{
    for (;;) {
        printf("%s", mesaj);
        fflush(stdout);
        satirOku(hedef, boyut);
        if (*hedef != '\0') {
            return;
        }
        printf("  ! Uyarı: Bu alan boş bırakılamaz.\n");
    }
}

/* Menü seçimini okur; 0-9 dışındaki veya tam sayı olmayan değerlerde
 * uyarı verip yeniden ister. */
static int menuSecimiOku(void)
{
    double d;

    for (;;) {
        d = sayiOku("Seçiminiz (0-9): ");
        if (d >= 0.0 && d <= (double)DENEY_SAYISI && d == (double)(int)d) {
            return (int)d;
        }
        printf("  ! Uyarı: %g menüde yok. Lütfen 0 ile %d arasında bir "
               "seçim yapınız.\n", d, DENEY_SAYISI);
    }
}

/* Kullanıcı sonucu okuyabilsin diye menüye dönmeden önce bekler. */
static void devamIcinBekle(void)
{
    char tampon[TAMPON_BOYUTU];
    printf("\nMenüye dönmek için Enter'a basınız...");
    fflush(stdout);
    satirOku(tampon, TAMPON_BOYUTU);
}


/* =====================================================================
 *  2) ÇIKTI YARDIMCI FONKSİYONLARI
 * ===================================================================== */

/* UTF-8 metnin ekranda kaç karakter kapladığını sayar.
 * printf("%-10s") byte saydığı için "Alüminyum" gibi Türkçe karakterli
 * adlarda hizalama kayar; bu fonksiyon gerçek karakter sayısını verir.
 * (UTF-8'de 10xxxxxx biçimindeki byte'lar devam byte'ıdır, sayılmaz.) */
static int ekranUzunlugu(const char *s)
{
    int n = 0;
    while (*s != '\0') {
        if ((((unsigned char)*s) & 0xC0) != 0x80) {
            n++;
        }
        s++;
    }
    return n;
}

/* Metni yazar ve verilen genişliğe kadar boşlukla doldurur. */
static void hizaliYaz(const char *s, int genislik)
{
    int bosluk = genislik - ekranUzunlugu(s);
    printf("%s", s);
    while (bosluk-- > 0) {
        putchar(' ');
    }
}

static void cizgiCiz(void)
{
    printf("------------------------------------------------------------\n");
}

/* Bir malzeme satırının "  Alüminyum : " kısmını yazar. */
static void malzemeEtiketiYaz(int indis)
{
    printf("  ");
    hizaliYaz(*(malzemeler + indis), AD_GENISLIGI);
    printf(" : ");
}

/* Her deney çıktısının en üstündeki "deney tutanağı" başlığı. */
static void tutanakBasligiYaz(int deneyNo, const char *parametreler)
{
    printf("\n================== DENEY TUTANAĞI ==================\n");
    printf("  Mühendis  : %s\n", muhendisAdi);
    printf("  Sicil No  : %s\n", sicilNo);
    printf("  Deney %d   : %s\n", deneyNo, *(deneyAdlari + deneyNo - 1));
    printf("  Girdiler  : %s\n", parametreler);
    cizgiCiz();
}

/* Sonuç dizisini calloc ile ayırır. Başarısızsa uyarı verir, NULL döner. */
static double *sonucDizisiAyir(void)
{
    double *dizi = (double *)calloc(MALZEME_SAYISI, sizeof(double));
    if (dizi == NULL) {
        printf("  ! HATA: Sonuç dizisi için bellek ayrılamadı "
               "(calloc NULL döndürdü). Deney iptal edildi.\n");
    }
    return dizi;
}


/* =====================================================================
 *  3) ORTAK EN YÜKSEK / EN DÜŞÜK FONKSİYONU (Bölüm 3.2)
 * ===================================================================== */

/* Sonuç dizisindeki en büyük ve en küçük değerin indislerini bulur.
 * Karşılaştırma işaretli yapılır (-1280 > -9000). Sadece kesin büyük (>)
 * ve kesin küçük (<) durumda güncellendiği için eşitlikte indisi küçük
 * olan malzeme kalır. */
void enBuyukEnKucuk(const double *sonuclar, int n, int *maxIndis, int *minIndis)
{
    int i;

    *maxIndis = 0;
    *minIndis = 0;

    for (i = 1; i < n; i++) {
        if (*(sonuclar + i) > *(sonuclar + *maxIndis)) {
            *maxIndis = i;
        }
        if (*(sonuclar + i) < *(sonuclar + *minIndis)) {
            *minIndis = i;
        }
    }
}

/* enBuyukEnKucuk fonksiyonunu çağırıp sonucu tutanak düzeninde yazar. */
static void enYuksekEnDusukYaz(const double *sonuclar, const char *birim)
{
    int maxIndis, minIndis;

    enBuyukEnKucuk(sonuclar, MALZEME_SAYISI, &maxIndis, &minIndis);

    cizgiCiz();
    printf("  ");
    hizaliYaz("En yüksek", AD_GENISLIGI);
    printf(" : %s (%.2f %s)\n", *(malzemeler + maxIndis),
           *(sonuclar + maxIndis), birim);
    printf("  ");
    hizaliYaz("En düşük", AD_GENISLIGI);
    printf(" : %s (%.2f %s)\n", *(malzemeler + minIndis),
           *(sonuclar + minIndis), birim);
}


/* =====================================================================
 *  4) HESAPLAMA FONKSİYONLARI
 *  Her deneyin formülü ayrı bir fonksiyondadır. Malzeme dizileri ve
 *  kullanıcı değerleri pointer olarak gelir; sonuç "sonuc" dizisine
 *  yazılır. Bu fonksiyonlar ekrana hiçbir şey yazmaz.
 * ===================================================================== */

/* Deney 1:  Q = m · c · ΔT   (J) */
void isiMiktariHesapla(const double *c, const double *m, const double *dT,
                       double *sonuc, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*m) * (*(c + i)) * (*dT);
    }
}

/* Deney 2:  ΔT = Q / (m · c)   (°C) */
void sicaklikDegisimiHesapla(const double *c, const double *Q, const double *m,
                             double *sonuc, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*Q) / ((*m) * (*(c + i)));
    }
}

/* Deney 3:  m = ρ · V   (kg) */
void kutleHesapla(const double *rho, const double *V, double *sonuc, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*(rho + i)) * (*V);
    }
}

/* Deney 4:  önce m = ρ · V, sonra C = m · c   (J/K)
 * Özkütle ve özgül ısı dizileri birlikte kullanılır. */
void isiSigasiHesapla(const double *rho, const double *c, const double *V,
                      double *kutle, double *sonuc, int n)
{
    int i;
    kutleHesapla(rho, V, kutle, n);               /* önce kütle bulunur */
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*(kutle + i)) * (*(c + i));
    }
}

/* Deney 5:  ΔL = L0 · α · ΔT
 * Sonuç dizisine ΔL milimetre cinsinden yazılır (m → mm için ×1000). */
void boycaUzamaHesapla(const double *alfa, const double *L0, const double *dT,
                       double *sonuc, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*L0) * (*(alfa + i)) * (*dT) * 1000.0;
    }
}

/* Deney 6:  ΔV = V0 · (3α) · ΔT
 * Sonuç cm³ cinsindendir (m³ → cm³ için ×1 000 000). */
void hacimceGenlesmeHesapla(const double *alfa, const double *V0,
                            const double *dT, double *sonuc, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*V0) * (3.0 * (*(alfa + i))) * (*dT) * 1000000.0;
    }
}

/* Deney 7:  P = k · A · (T1 - T2) / d   (W)  — Fourier yasası */
void isiIletimiHesapla(const double *k, const double *A, const double *d,
                       const double *T1, const double *T2,
                       double *sonuc, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*(k + i)) * (*A) * ((*T1) - (*T2)) / (*d);
    }
}

/* Deney 8:  t = m · c · ΔT / P   (s) */
void isiticiSuresiHesapla(const double *c, const double *m, const double *dT,
                          const double *P, double *sonuc, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        *(sonuc + i) = (*m) * (*(c + i)) * (*dT) / (*P);
    }
}

/* Deney 9:  T_son = (m1·c·T1 + m2·c_su·T2) / (m1·c + m2·c_su)   (°C) */
void isilDengeHesapla(const double *c, const double *m1, const double *T1,
                      const double *m2, const double *T2,
                      double *sonuc, int n)
{
    int i;
    double pay, payda;
    for (i = 0; i < n; i++) {
        pay   = (*m1) * (*(c + i)) * (*T1) + (*m2) * C_SU * (*T2);
        payda = (*m1) * (*(c + i)) + (*m2) * C_SU;
        *(sonuc + i) = pay / payda;
    }
}


/* =====================================================================
 *  5) DENEY FONKSİYONLARI
 *  Her biri: girdileri alır → calloc ile sonuç dizisi ayırır →
 *  hesaplama fonksiyonunu çağırır → tutanağı yazar → free eder.
 *  Deney tamamlanırsa 1, bellek ayrılamazsa 0 döndürür.
 * ===================================================================== */

/* Yorum metinleri: aynı işarete göre "aldı/verdi" ifadesini seçer. */
static const char *isiYorumu(double q)
{
    return (q > 0) ? "cisim ısı aldı" : (q < 0) ? "cisim ısı verdi"
                                                : "ısı alışverişi yok";
}

static const char *sicaklikYorumu(double dT)
{
    return (dT > 0) ? "ısındı" : (dT < 0) ? "soğudu" : "değişmedi";
}

/* ------------------------- DENEY 1 ------------------------- */
static int deney1_IsiMiktari(void)
{
    double m, dT, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i;

    printf("\n>>> Deney 1: Isı Miktarı  (Q = m·c·ΔT)\n");
    m  = negatifOlmayanOku("  Cismin kütlesi m (kg)          : ", "Kütle");
    dT = sayiOku          ("  Sıcaklık değişimi ΔT (°C)      : ");

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    isiMiktariHesapla(ozgulIsi, &m, &dT, sonuclar, MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler, "m = %.2f kg, ΔT = %.2f °C", m, dT);
    tutanakBasligiYaz(1, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        printf("Q = %12.2f J   (%s)\n", *(sonuclar + i),
               isiYorumu(*(sonuclar + i)));
    }
    enYuksekEnDusukYaz(sonuclar, "J");

    printf("\n  Yorum: Q özgül ısıyla doğru orantılıdır. Özgül ısısı büyük\n"
           "  malzeme, aynı sıcaklık değişimi için daha çok enerji alışverişi\n"
           "  yapar. ΔT > 0 ise cisim ısı alır, ΔT < 0 ise ısı verir.\n");

    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 2 ------------------------- */
static int deney2_SicaklikDegisimi(void)
{
    double Q, m, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i;

    printf("\n>>> Deney 2: Sıcaklık Değişimi  (ΔT = Q / (m·c))\n");
    Q = sayiOku        ("  Cisme verilen ısı Q (J)        : ");
    m = sifirOlmayanOku("  Cismin kütlesi m (kg)          : ", "Kütle");

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    sicaklikDegisimiHesapla(ozgulIsi, &Q, &m, sonuclar, MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler, "Q = %.2f J, m = %.2f kg", Q, m);
    tutanakBasligiYaz(2, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        printf("ΔT = %10.2f °C   (cisim %s)\n", *(sonuclar + i),
               sicaklikYorumu(*(sonuclar + i)));
    }
    enYuksekEnDusukYaz(sonuclar, "°C");

    printf("\n  Yorum: ΔT özgül ısıyla ters orantılıdır. Aynı ısı ve kütlede\n"
           "  özgül ısısı küçük olan Kurşun en çok, özgül ısısı büyük olan\n"
           "  Alüminyum en az ısınır (Q negatifse aynı oranda soğurlar).\n");

    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 3 ------------------------- */
static int deney3_KutleOlcum(void)
{
    double V, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i;

    printf("\n>>> Deney 3: Kütle Ölçümü  (m = ρ·V)\n");
    V = negatifOlmayanOku("  Numunenin hacmi V (m³)         : ", "Hacim");

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    kutleHesapla(ozkutle, &V, sonuclar, MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler, "V = %g m³", V);
    tutanakBasligiYaz(3, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        printf("m = %12.2f kg   (ρ = %.0f kg/m³)\n", *(sonuclar + i),
               *(ozkutle + i));
    }
    enYuksekEnDusukYaz(sonuclar, "kg");

    printf("\n  Yorum: Hacim aynı olduğunda kütle yalnızca özkütleye bağlıdır.\n"
           "  Özkütlesi en büyük Altın en ağır, en küçük Cam en hafif olur.\n");

    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 4 ------------------------- */
static int deney4_IsiSigasi(void)
{
    double V, *kutleler, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i;

    printf("\n>>> Deney 4: Isı Sığası  (C = ρ·V·c)\n");
    V = negatifOlmayanOku("  Numunenin hacmi V (m³)         : ", "Hacim");

    /* Bu deneyde ara sonuç (kütle) için de bir dizi ayrılır. */
    kutleler = sonucDizisiAyir();
    if (kutleler == NULL) {
        return 0;
    }
    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        free(kutleler);                 /* ilk ayrılan bellek sızmasın */
        return 0;
    }

    isiSigasiHesapla(ozkutle, ozgulIsi, &V, kutleler, sonuclar,
                     MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler, "V = %g m³", V);
    tutanakBasligiYaz(4, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        printf("m = %10.2f kg  ->  C = %12.2f J/K\n", *(kutleler + i),
               *(sonuclar + i));
    }
    enYuksekEnDusukYaz(sonuclar, "J/K");

    printf("\n  Yorum: Isı sığası, cismin sıcaklığını 1 K artırmak için gereken\n"
           "  ısıdır. Hem özkütle hem özgül ısı etkilidir; bu yüzden en ağır\n"
           "  malzeme her zaman en büyük ısı sığasına sahip olmaz.\n");

    free(kutleler);
    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 5 ------------------------- */
static int deney5_BoycaUzama(void)
{
    double L0, dT, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i;

    printf("\n>>> Deney 5: Boyca Uzama  (ΔL = L0·α·ΔT)\n");
    L0 = negatifOlmayanOku("  Çubuğun ilk boyu L0 (m)        : ", "Uzunluk");
    dT = sayiOku          ("  Sıcaklık değişimi ΔT (°C)      : ");

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    boycaUzamaHesapla(uzamaKatsayisi, &L0, &dT, sonuclar, MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler, "L0 = %.2f m, ΔT = %.2f °C", L0, dT);
    tutanakBasligiYaz(5, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        /* Son boy: L = L0 + ΔL  (ΔL mm olduğu için 1000'e bölünür) */
        printf("ΔL = %9.2f mm   L = %.6f m\n", *(sonuclar + i),
               L0 + *(sonuclar + i) / 1000.0);
    }
    enYuksekEnDusukYaz(sonuclar, "mm");

    printf("\n  Yorum: Uzama, α katsayısıyla doğru orantılıdır. α'sı en büyük\n"
           "  Kurşun en çok, en küçük Titanyum en az uzar. Uzama çok küçük\n"
           "  olduğundan ΔL mm, L ise 6 basamakla yazdırılmıştır.\n");

    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 6 ------------------------- */
static int deney6_HacimceGenlesme(void)
{
    double V0, dT, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i;

    printf("\n>>> Deney 6: Hacimce Genleşme  (ΔV = V0·3α·ΔT)\n");
    V0 = negatifOlmayanOku("  Cismin ilk hacmi V0 (m³)       : ", "Hacim");
    dT = sayiOku          ("  Sıcaklık değişimi ΔT (°C)      : ");

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    hacimceGenlesmeHesapla(uzamaKatsayisi, &V0, &dT, sonuclar,
                           MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler, "V0 = %g m³, ΔT = %.2f °C", V0, dT);
    tutanakBasligiYaz(6, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        printf("ΔV = %10.2f cm³   (3α = %.2e 1/K)\n", *(sonuclar + i),
               3.0 * (*(uzamaKatsayisi + i)));
    }
    enYuksekEnDusukYaz(sonuclar, "cm³");

    printf("\n  Yorum: İzotrop katılar her yönde eşit genleştiği için hacimce\n"
           "  genleşme katsayısı yaklaşık 3α alınır. Sıralama Deney 5 ile\n"
           "  aynıdır; ΔT negatifse cisim büzülür (ΔV < 0).\n");

    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 7 ------------------------- */
static int deney7_IsiIletimi(void)
{
    double A, d, T1, T2, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i;

    printf("\n>>> Deney 7: Isı İletimi  (P = k·A·(T1-T2)/d)\n");
    A  = negatifOlmayanOku("  Levhanın alanı A (m²)          : ", "Alan");
    d  = sifirOlmayanOku  ("  Levhanın kalınlığı d (m)       : ", "Kalınlık");
    T1 = sayiOku          ("  Sıcak taraf sıcaklığı T1 (°C)  : ");
    T2 = sayiOku          ("  Soğuk taraf sıcaklığı T2 (°C)  : ");

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    isiIletimiHesapla(isiIletkenligi, &A, &d, &T1, &T2, sonuclar,
                      MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler,
             "A = %.2f m², d = %g m, T1 = %.2f °C, T2 = %.2f °C", A, d, T1, T2);
    tutanakBasligiYaz(7, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        printf("P = %14.2f W   (k = %.1f W/m·K)\n", *(sonuclar + i),
               *(isiIletkenligi + i));
    }
    enYuksekEnDusukYaz(sonuclar, "W");

    if (T1 > T2) {
        printf("\n  Yorum: Isı, sıcak taraftan (T1) soğuk tarafa (T2) akar.\n");
    } else if (T1 < T2) {
        printf("\n  Yorum: T1 < T2 girildi; ısı ters yönde (T2'den T1'e) akar,\n"
               "  bu yüzden P değerleri negatiftir.\n");
    } else {
        printf("\n  Yorum: T1 = T2 olduğu için sıcaklık farkı yok, ısı akmaz.\n");
    }
    printf("  Isı iletkenliği büyük metaller (Gümüş, Bakır) ısıyı çok hızlı\n"
           "  iletir; Cam ise iyi bir yalıtkandır.\n");

    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 8 ------------------------- */
static int deney8_IsiticiSuresi(void)
{
    double m, dT, P, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    long toplamSaniye;
    int i;

    printf("\n>>> Deney 8: Isıtıcı Süresi  (t = m·c·ΔT / P)\n");
    m = negatifOlmayanOku("  Cismin kütlesi m (kg)          : ", "Kütle");

    /* Isıtıcı soğutma yapamaz: ΔT negatifse yeniden istenir. */
    for (;;) {
        dT = sayiOku("  İstenen sıcaklık artışı ΔT (°C): ");
        if (dT >= 0.0) {
            break;
        }
        printf("  ! Uyarı: Isıtıcı soğutma yapamaz; ΔT negatif olamaz. "
               "Lütfen yeniden giriniz.\n");
    }

    P = sifirOlmayanOku("  Isıtıcının gücü P (W)          : ", "Güç");

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    isiticiSuresiHesapla(ozgulIsi, &m, &dT, &P, sonuclar, MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler,
             "m = %.2f kg, ΔT = %.2f °C, P = %.2f W", m, dT, P);
    tutanakBasligiYaz(8, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        toplamSaniye = (long)(*(sonuclar + i) + 0.5);   /* en yakın saniye */
        malzemeEtiketiYaz(i);
        printf("t = %12.2f s   (%ld dk : %02ld sn)\n", *(sonuclar + i),
               toplamSaniye / 60, toplamSaniye % 60);
    }
    enYuksekEnDusukYaz(sonuclar, "s");

    printf("\n  Yorum: Gereken süre özgül ısıyla doğru orantılıdır. Aynı güçteki\n"
           "  ısıtıcı Kurşunu en kısa, Alüminyumu en uzun sürede ısıtır.\n");

    free(sonuclar);
    return 1;
}

/* ------------------------- DENEY 9 ------------------------- */
static int deney9_IsilDenge(void)
{
    double m1, T1, m2, T2, *sonuclar;
    char girdiler[TAMPON_BOYUTU];
    int i, durum;

    printf("\n>>> Deney 9: Isıl Denge / Kalorimetre\n");
    printf("    (T_son = (m1·c·T1 + m2·c_su·T2) / (m1·c + m2·c_su))\n");
    m1 = negatifOlmayanOku("  Malzemenin kütlesi m1 (kg)     : ", "Kütle");
    T1 = sayiOku          ("  Malzemenin sıcaklığı T1 (°C)   : ");
    m2 = negatifOlmayanOku("  Suyun kütlesi m2 (kg)          : ", "Kütle");
    T2 = sayiOku          ("  Suyun sıcaklığı T2 (°C)        : ");

    /* m1 ve m2 birlikte sıfırsa payda sıfır olur: ikisi yeniden istenir. */
    while (m1 == 0.0 && m2 == 0.0) {
        printf("  ! Uyarı: m1 ve m2 aynı anda sıfır olamaz (payda sıfır olur).\n"
               "  Lütfen iki kütleyi yeniden giriniz.\n");
        m1 = negatifOlmayanOku("  Malzemenin kütlesi m1 (kg)     : ", "Kütle");
        m2 = negatifOlmayanOku("  Suyun kütlesi m2 (kg)          : ", "Kütle");
    }

    sonuclar = sonucDizisiAyir();
    if (sonuclar == NULL) {
        return 0;
    }

    isilDengeHesapla(ozgulIsi, &m1, &T1, &m2, &T2, sonuclar, MALZEME_SAYISI);

    snprintf(girdiler, sizeof girdiler,
             "m1 = %.2f kg, T1 = %.2f °C, m2 = %.2f kg, T2 = %.2f °C",
             m1, T1, m2, T2);
    tutanakBasligiYaz(9, girdiler);

    for (i = 0; i < MALZEME_SAYISI; i++) {
        malzemeEtiketiYaz(i);
        printf("T_son = %8.2f °C\n", *(sonuclar + i));
    }
    enYuksekEnDusukYaz(sonuclar, "°C");

    /* durum: 1 (T1 > T2), -1 (T1 < T2), 0 (T1 = T2) */
    durum = (T1 > T2) - (T1 < T2);
    printf("\n  Yorum: ");
    switch (durum) {
        case 1:
            printf("Malzeme sudan sıcak: malzeme ısı verdi, su ısı aldı.\n");
            break;
        case -1:
            printf("Malzeme sudan soğuk: malzeme ısı aldı, su ısı verdi.\n");
            break;
        default:
            printf("Sıcaklıklar eşit: ısı alışverişi olmadı.\n");
            break;
    }
    printf("  Suyun özgül ısısı (4186 J/kg·K) metallerden çok büyük olduğu\n"
           "  için denge sıcaklığı suyun sıcaklığına yakın çıkar.\n");

    free(sonuclar);
    return 1;
}


/* =====================================================================
 *  6) MENÜ VE PROGRAM AKIŞI
 * ===================================================================== */

static void karsilamaYaz(void)
{
    printf("============================================================\n");
    printf("          ISIL DENEY LABORATUVARI SİMÜLASYONU\n");
    printf("     8 malzeme  |  9 deney  |  SI birim sistemi\n");
    printf("============================================================\n");
}

static void muhendisBilgileriniAl(void)
{
    printf("\nLütfen laboratuvar giriş bilgilerinizi giriniz.\n");
    metinOku("  Mühendis adı soyadı : ", muhendisAdi, TAMPON_BOYUTU);
    metinOku("  Laboratuvar sicil no: ", sicilNo, TAMPON_BOYUTU);
    printf("\nHoş geldiniz, %s (Sicil: %s).\n", muhendisAdi, sicilNo);
}

static void menuYaz(void)
{
    int i;

    printf("\n======================= DENEY MENÜSÜ =======================\n");
    for (i = 0; i < DENEY_SAYISI; i++) {
        printf("  %d. %s\n", i + 1, *(deneyAdlari + i));
    }
    printf("  0. Çıkış (oturum özeti)\n");
    printf("============================================================\n");
}

/* Menüde 0 seçildiğinde oturumda yapılan deneylerin özetini yazar. */
static void oturumOzetiYaz(const int *deneySayilari, int toplam)
{
    int i;

    printf("\n===================== OTURUM ÖZETİ =====================\n");
    printf("  Mühendis : %s\n", muhendisAdi);
    printf("  Sicil No : %s\n", sicilNo);
    printf("  Bu oturumda yapılan toplam deney sayısı: %d\n", toplam);

    if (toplam > 0) {
        cizgiCiz();
        for (i = 0; i < DENEY_SAYISI; i++) {
            if (*(deneySayilari + i) > 0) {
                printf("  %d. ", i + 1);
                hizaliYaz(*(deneyAdlari + i), 33);
                printf(" : %d kez\n", *(deneySayilari + i));
            }
        }
    }
    printf("========================================================\n");
    printf("Laboratuvar oturumu kapatıldı. İyi çalışmalar!\n");
}

int main(void)
{
    int deneySayilari[DENEY_SAYISI] = {0};   /* her deneyin kaç kez yapıldığı */
    int toplamDeney = 0;
    int secim, tamamlandi;

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);             /* Türkçe karakterleri göster */
    SetConsoleCP(CP_UTF8);
#endif

    karsilamaYaz();
    muhendisBilgileriniAl();

    do {
        menuYaz();
        secim = menuSecimiOku();
        tamamlandi = 0;

        switch (secim) {
            case 1: tamamlandi = deney1_IsiMiktari();        break;
            case 2: tamamlandi = deney2_SicaklikDegisimi();  break;
            case 3: tamamlandi = deney3_KutleOlcum();        break;
            case 4: tamamlandi = deney4_IsiSigasi();         break;
            case 5: tamamlandi = deney5_BoycaUzama();        break;
            case 6: tamamlandi = deney6_HacimceGenlesme();   break;
            case 7: tamamlandi = deney7_IsiIletimi();        break;
            case 8: tamamlandi = deney8_IsiticiSuresi();     break;
            case 9: tamamlandi = deney9_IsilDenge();         break;
            default: break;                                  /* 0: çıkış */
        }

        if (tamamlandi) {
            (*(deneySayilari + secim - 1))++;
            toplamDeney++;
            devamIcinBekle();
        }
    } while (secim != 0);

    oturumOzetiYaz(deneySayilari, toplamDeney);
    return 0;
}
