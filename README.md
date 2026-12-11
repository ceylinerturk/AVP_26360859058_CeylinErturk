# AVP_26360859058_CeylinErturk  
# Isıl Deney Laboratuvarı Simülasyonu

Bir malzeme mühendisinin laboratuvarda **sekiz farklı malzeme** üzerinde **dokuz ısıl deney** yapmasını taklit eden, C dilinde yazılmış konsol tabanlı bir simülasyondur.

> Algoritmalar ve Programlama dersi proje ödevi (2026-2027 Güz Dönemi)

## Özellikler

- Mühendis adı ve sicil numarası ile açılan bir laboratuvar oturumu
- 9 deney, her biri 8 malzeme için ayrı ayrı hesaplanır
- Her deneyin sonunda **en yüksek** ve **en düşük** sonucu veren malzeme
- Hizalanmış, okunaklı bir "deney tutanağı" çıktısı ve deney başına fiziksel yorum
- Hatalı girişlere karşı koruma (harf, negatif değer, sıfıra bölme, menü dışı seçim)
- Çıkışta o oturumda yapılan deneylerin özeti
- Tamamen SI birimleri (kg, m, s, J, W, K)

## Deneyler

| # | Deney | Formül | Çıktı |
|---|-------|--------|-------|
| 1 | Isı Miktarı | Q = m·c·ΔT | Q (J) |
| 2 | Sıcaklık Değişimi | ΔT = Q / (m·c) | ΔT (°C) |
| 3 | Kütle Ölçümü | m = ρ·V | m (kg) |
| 4 | Isı Sığası | C = ρ·V·c | C (J/K) |
| 5 | Boyca Uzama | ΔL = L₀·α·ΔT | ΔL (mm), L (m) |
| 6 | Hacimce Genleşme | ΔV = V₀·3α·ΔT | ΔV (cm³) |
| 7 | Isı İletimi | P = k·A·(T₁−T₂) / d | P (W) |
| 8 | Isıtıcı Süresi | t = m·c·ΔT / P | t (s, dk:sn) |
| 9 | Isıl Denge (Kalorimetre) | T_son = (m₁cT₁ + m₂c_su·T₂) / (m₁c + m₂c_su) | T_son (°C) |

## Malzemeler

| İndis | Malzeme | c (J/kg·K) | ρ (kg/m³) | α (1/K) | k (W/m·K) |
|---|---|---|---|---|---|
| 0 | Alüminyum | 900 | 2700 | 23×10⁻⁶ | 237 |
| 1 | Bakır | 385 | 8960 | 17×10⁻⁶ | 401 |
| 2 | Demir | 450 | 7870 | 12×10⁻⁶ | 80 |
| 3 | Gümüş | 235 | 10490 | 19×10⁻⁶ | 429 |
| 4 | Altın | 129 | 19300 | 14×10⁻⁶ | 318 |
| 5 | Kurşun | 128 | 11340 | 29×10⁻⁶ | 35 |
| 6 | Titanyum | 523 | 4510 | 8.6×10⁻⁶ | 22 |
| 7 | Cam | 840 | 2500 | 9×10⁻⁶ | 1.0 |

Suyun özgül ısısı: `c_su = 4186 J/kg·K`

## Derleme ve Çalıştırma

Gereken tek şey bir C derleyicisi (GCC, Clang veya MinGW). Harici kütüphane yoktur.

**Linux / macOS**

```bash
gcc -std=c99 -Wall -Wextra -o isil_deney isil_deney.c
./isil_deney
```

**Windows (MinGW / Dev-C++ / Code::Blocks)**

```bash
gcc -std=c99 -Wall -Wextra -o isil_deney.exe isil_deney.c
isil_deney.exe
```

Windows'ta program, Türkçe karakterlerin doğru görünmesi için konsolu otomatik olarak UTF-8'e geçirir. Karakterler yine de bozuk görünürse komut isteminde önce `chcp 65001` çalıştırın.

## Kullanım

1. Program açılınca mühendis adı ve laboratuvar sicil numarası girilir.
2. Menüden 1–9 arasında bir deney seçilir.
3. Deneyin istediği değerler girilir (ondalık ayırıcı olarak `.` veya `,` kullanılabilir).
4. Sekiz malzemenin sonuçları, en yüksek/en düşük malzeme ve kısa bir yorum ekrana basılır.
5. Enter ile menüye dönülür. `0` girilince oturum özeti yazdırılır ve program kapanır.

### Örnek Çıktı (Deney 1, m = 1 kg, ΔT = 10 °C)

```
================== DENEY TUTANAĞI ==================
  Mühendis  : Ad Soyad
  Sicil No  : 12345
  Deney 1   : Isı Miktarı Deneyi
  Girdiler  : m = 1.00 kg, ΔT = 10.00 °C
------------------------------------------------------------
  Alüminyum  : Q =      9000.00 J   (cisim ısı aldı)
  Bakır      : Q =      3850.00 J   (cisim ısı aldı)
  Demir      : Q =      4500.00 J   (cisim ısı aldı)
  Gümüş      : Q =      2350.00 J   (cisim ısı aldı)
  Altın      : Q =      1290.00 J   (cisim ısı aldı)
  Kurşun     : Q =      1280.00 J   (cisim ısı aldı)
  Titanyum   : Q =      5230.00 J   (cisim ısı aldı)
  Cam        : Q =      8400.00 J   (cisim ısı aldı)
------------------------------------------------------------
  En yüksek  : Alüminyum (9000.00 J)
  En düşük   : Kurşun (1280.00 J)
```

## Girdi Doğrulama

| Durum | Programın davranışı |
|---|---|
| Sayı yerine harf veya boş giriş | Uyarı verir, değeri yeniden ister |
| Negatif kütle, uzunluk, alan, hacim, kalınlık, güç | Ternary operatörle mutlak değere çevirir ve uyarır |
| Deney 2'de m = 0, Deney 7'de d = 0, Deney 8'de P = 0 | Sıfıra bölme uyarısı verir, değeri yeniden ister |
| Deney 8'de ΔT < 0 | "Isıtıcı soğutma yapamaz" uyarısı verir, değeri yeniden ister |
| Deney 9'da m₁ = m₂ = 0 | Uyarı verir, iki kütleyi yeniden ister |
| Menü dışı seçim (örn. 12, -3, 2.5) | Uyarı verir, seçimi yeniden ister |

## Teknik Notlar

Proje, ödevin zorunlu kurallarına göre yazılmıştır:

- **Struct yok:** Malzeme bilgileri aynı indisli paralel dizilerde tutulur (`malzemeler`, `ozgulIsi`, `ozkutle`, `uzamaKatsayisi`, `isiIletkenligi`).
- **Pointer aritmetiği:** Dizi elemanlarına yalnızca `*(dizi + i)` biçiminde erişilir; `dizi[i]` kullanılmaz.
- **Dinamik bellek:** Her deneyin 8 elemanlı sonuç dizisi `calloc` ile ayrılır, `NULL` kontrolü yapılır ve yazdırmadan sonra `free` ile bırakılır.
- **Ortak karşılaştırma fonksiyonu:** En yüksek/en düşük malzeme `enBuyukEnKucuk()` ile bulunur. Eşitlikte indisi küçük olan malzeme seçilir.
- **Ayrı hesaplama fonksiyonları:** Her deneyin formülü kendi fonksiyonundadır. Diziler ve kullanıcı değerleri bu fonksiyonlara pointer olarak gönderilir.

## Dosya Yapısı

```
.
├── isil_deney.c   # Programın tüm kaynak kodu
└── README.md      # Bu dosya
```

## Hazırlayan
Ceylin ertürk
26360859058

- **Ad Soyad:** _(doldurunuz)_
- **Öğrenci No:** _(doldurunuz)_
- **Şube:** _(doldurunuz)_
