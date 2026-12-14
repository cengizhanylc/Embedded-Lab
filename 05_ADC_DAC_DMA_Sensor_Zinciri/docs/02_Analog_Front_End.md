# Analog Front-End ve MCU ADC Arayüzü

## 1. Sınır nerede başlar?

MCU ADC pini her sensörün her koşulda doğrudan bağlanabileceği evrensel bir analog giriş değildir. Sensörün elektriksel çıkışı ile MCU ADC girişinin gereksinimleri arasındaki uyumu sağlayan devreye analog front-end denir.

```text
Sensör
  │
  ├─ Besleme ve ortak GND
  ▼
Aşırı gerilim / ESD koruması
  ▼
Seviye ölçekleme veya seviye kaydırma
  ▼
Buffer / yükselteç
  ▼
Anti-aliasing alçak geçiren filtre
  ▼
MCU ADC pini
```

Her uygulamada bu blokların hepsi bulunmak zorunda değildir. Tasarım sensör çıkış aralığına, bant genişliğine, kaynak empedansına, kablo uzunluğuna ve gürültü ortamına göre yapılır.

## 2. Gerilim aralığı ve koruma

STM32F401RE ADC girişinin gerilimi referans aralığını aşmamalıdır. NUCLEO-F401RE üzerinde PA0, Arduino A0 pininde ADC1_IN0 olarak dışarı çıkarılmıştır.

- 5 V sensör çıkışını PA0'a doğrudan bağlama.
- Sensör ve MCU arasında ortak toprak referansı oluştur.
- Gerilim bölücü kullanılıyorsa direnç toleransı, ADC giriş empedansı ve sampling time etkisini hesaba kat.
- Seri direnç ve clamp/TVS koruması seçilecekse ADC pininin mutlak maksimum değerlerini ve koruma elemanının kaçak akımını kontrol et.
- Uzun kablolarda ESD, EMI ve transient gerilimler için koruma tasarla.

## 3. Gerilim bölücü

Sensör çıkışı ADC aralığından büyükse direnç bölücü ile ölçeklenebilir:

```text
V_ADC = V_sensor × R_bottom / (R_top + R_bottom)
```

Bölücü oranı sensörün maksimum çıkışında ADC pinini güvenli aralıkta tutmalıdır. Bölücünün Thevenin eşdeğer direnci ADC örnekleme kondansatörünü yeterince hızlı şarj edemeyecek kadar yüksekse ölçüm hatası oluşabilir. Daha düşük direnç veya op-amp buffer değerlendirilebilir.

## 4. Buffer ve sample-and-hold

ADC örnekleme anahtarı açıldığında dahili kondansatör dış kaynaktan şarj olur. Zayıf sürülen veya yüksek empedanslı sensör çıkışı bu kondansatörü seçilen sampling time içinde yeterince şarj edemeyebilir.

Bir op-amp voltage follower, sensörün yüklenmesini azaltıp ADC'ye düşük çıkış empedansı sağlayabilir. Op-amp seçerken giriş common-mode aralığı, çıkış swing'i, offset ve bias akımları, gain-bandwidth, slew rate, besleme ve kararlılık incelenmelidir.

## 5. Anti-aliasing filtresi

Örnekleme frekansının yarısının üzerindeki giriş bileşenleri aliasing oluşturabilir. ADC öncesinde analog alçak geçiren filtre kullanılır. Birinci dereceden RC filtre için:

```text
f_c = 1 / (2 × pi × R × C)
```

Örnek olarak 3.3 kΩ ve 100 nF yaklaşık 482 Hz kesim frekansı verir. Bu yalnızca hesap örneğidir. Uygun kesim frekansı sinyal bant genişliği, örnekleme hızı ve gerekli stopband bastırmasına göre seçilmelidir. Tek kutuplu RC filtre yüksek frekansları sınırlı eğimle bastırır.

## 6. Kart üzerinde ilk bağlantı

### Potansiyometre deneyi

| Potansiyometre | NUCLEO-F401RE |
|---|---|
| Dış uç 1 | 3.3 V |
| Dış uç 2 | GND |
| Orta uç (wiper) | PA0 / A0 |

Potansiyometre ADC giriş aralığında kontrol edilebilir test sinyali sağlar.

### Analog sensör deneyi

0–3.3 V aralığında çıkış veren sensör seç. Besleme gerilimi, çıkış empedansı, çıkış aralığı ve bant genişliğini veri sayfasından kontrol et. Sensör GND'si ile Nucleo GND ortak olmalıdır.

TMP36 kullanılacaksa 3.3 V besleme koşulunu ve veri sayfasındaki pin yönünü kontrol et. `signal_processing.c` içindeki dönüşüm yalnızca TMP36'nın 10 mV/°C ve 500 mV offset transfer fonksiyonu için örnektir.

## 7. Ölçüm ve hata ayıklama

- Multimetre ile sensör çıkışını doğrudan ADC pininde ölç.
- Osiloskop ile gürültü, ripple ve filtre davranışını incele.
- Sensör bağlantısını çıkarıp girişin floating kalmasının ölçümü nasıl etkilediğini gözlemle; bu kodları geçerli sensör verisi sayma.
- Sabit DC girişle ADC histogramını incele.
- Sampling time artırıldığında sonuç değişiyorsa kaynak empedansı veya analog yerleşim sorununu araştır.
- MCU analog beslemesi, VREF+ ve GND dönüş yollarını değerlendir.

## 8. Tasarım ilkesi

ADC yazılımı kötü analog tasarımı telafi edemez. Yanlış gerilim aralığı, kötü topraklama, aliasing, aşırı kaynak empedansı veya yetersiz koruma DMA ve filtre kodundan bağımsız olarak ölçüm kalitesini bozar.
