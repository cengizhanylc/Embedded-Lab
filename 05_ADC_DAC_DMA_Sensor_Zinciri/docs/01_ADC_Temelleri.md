# ADC Temelleri: Örnekleme, Referans ve Doğruluk

## 1. ADC ne yapar?

Analog-dijital dönüştürücü (ADC), sürekli değişebilen analog gerilimi sayısal kodlara dönüştürür. STM32F401RE içindeki ADC, successive-approximation (SAR) mimarisini kullanır ve 12-bit çözünürlüğe kadar yapılandırılabilir.

ADC kodunu yorumlarken yalnızca bit sayısına bakmak yeterli değildir. Referans gerilimi, giriş kaynağının empedansı, sample time, gürültü, analog filtreleme ve kalibrasyon birlikte değerlendirilmelidir.

## 2. Sampling theorem ve aliasing

Bir analog sinyalin en yüksek anlamlı frekansı `f_max` ise teorik olarak örnekleme frekansı:

```text
f_sample > 2 × f_max
```

olmalıdır. Bu koşul sağlanmazsa yüksek frekans bileşenleri daha düşük frekanslı bileşenlermiş gibi görünerek aliasing oluşturabilir.

**Örnek:** 100 Hz'e kadar anlamlı bileşenleri olan sensör için 200 sample/s teorik sınırdır. Gerçek tasarımda anti-aliasing filtresine geçiş bandı bırakmak ve örnekleme frekansını daha yüksek seçmek gerekir.

Dijital filtre, ADC'ye ulaşmadan oluşmuş aliasing'i geri alamaz. Aliasing'i önlemek için ADC girişinden önce analog alçak geçiren filtre gerekir.

## 3. Reference voltage ve ADC kodu

ADC giriş aralığı VREF− ile VREF+ arasındadır. 12-bit çözünürlükte 4096 kod seviyesi vardır.

```text
N_levels = 2^N
LSB = (VREF+ - VREF-) / 4096
V_in ≈ ADC_code × VREF / 4095
```

VREF− = 0 V ve VREF+ = 3.3 V varsayılırsa ideal LSB yaklaşık 0.806 mV olur. Son formül uç nokta ölçeklemesi için pratik bir yaklaşık değerdir; hassas ölçümde referans gerilimi ve ADC hata kaynakları hesaba katılmalıdır.

## 4. Quantization

ADC sürekli analog genlikleri sonlu sayıda dijital seviyeye yuvarlar. İdeal dönüştürücüde quantization hatası yaklaşık ±0.5 LSB'dir. Gerçek MCU'da offset, gain, integral nonlinearity, differential nonlinearity, referans gürültüsü ve termal gürültü gibi ek hata kaynakları vardır.

Daha yüksek çözünürlük her zaman daha doğru ölçüm anlamına gelmez. Gürültülü referans, kötü PCB yerleşimi veya yüksek empedanslı sensör kaynağı 12-bit ADC'nin pratik çözünürlüğünü düşürebilir.

## 5. Sample-and-hold, giriş empedansı ve settling

ADC örnekleme sırasında giriş sinyalini dahili sample-and-hold kondansatörüne bağlar. Kondansatörün giriş gerilimine yeterince yaklaşması için belirli bir süre gerekir.

Basitleştirilmiş RC yaklaşımında:

```text
tau = R_source × C_sample
```

Birinci dereceden sistemde hata yaklaşık `exp(-t/tau)` oranında azalır. 12-bit ADC'de tam ölçekli bir adım sonrasında yarım LSB seviyesine yaklaşmak için kaba tasarım kuralı yaklaşık 9 zaman sabitidir. Gerçek hesapta MCU datasheet'indeki ADC switch resistance, sample capacitor ve kaynak empedansı değerleri kullanılmalıdır.

Kaynak empedansı yüksekse daha uzun sampling time seç, gerekirse op-amp buffer kullan ve ADC girişindeki RC ağının sensör dinamiğini bozmadığını doğrula.

## 6. Sampling time ve conversion time

STM32F401 ADC dönüşüm süresi, seçilen sampling time ile SAR dönüşüm çevrimlerinin toplamıdır:

```text
T_conversion = (T_sampling + 12 ADC cycles) / f_ADCCLK
```

Örnekte ADC clock 21 MHz ve sampling time 84 cycle olduğundan dönüşüm yaklaşık 4.57 µs sürer. Timer 1 kHz'de tetiklendiğinde iki tetikleme arasında 1 ms vardır. ADC dönüşümü ve DMA aktarımı bu aralıkta tamamlanmalıdır.

## 7. Oversampling ve averaging

Birden fazla örneği ortalamak rastgele ve birbirinden bağımsız gürültünün etkisini azaltabilir:

```text
average = (x_1 + x_2 + ... + x_M) / M
```

Bağımsız gürültü varsayımında standart sapma yaklaşık `sqrt(M)` oranında azalır. İdeal koşullarda `4^n` örnek ortalaması n ek bitlik çözünürlük kazanımı sağlayabilir. Bunun için uygun gürültü/dither, yeterli örnek sayısı, kararlı referans ve sinyalin örnekler arasında aşırı değişmemesi gerekir. Ortalama almak tek başına ADC'nin fiziksel doğruluğunu artırmaz.

Bu modüldeki `signal_processing.c` 64 örneklik blok ortalaması ve basit IIR filtre uygular. Bu, averaging kavramını gözlemlemek için başlangıç çalışmasıdır; otomatik olarak 12-bit ADC'yi daha yüksek doğruluklu ADC'ye dönüştürmez.

## 8. Offset ve gain calibration

Basit doğrusal kalibrasyon modeli:

```text
code_corrected = (code_raw - offset) × gain
```

- **Offset calibration:** ADC girişini bilinen 0 V seviyesine bağlayarak sıfır kod hatasını ölç.
- **Gain calibration:** Bilinen hassas bir referans uygula ve ölçülen eğimi ideal değerle karşılaştır.
- **Reference calibration:** Kod-gerilim dönüşümünde gerçek VDDA/VREF+ değerini kullan.

`signal_processing.h` içindeki `g_adc_offset_counts`, `g_adc_gain_q15` ve `g_adc_reference_mv` değişkenlerini debugger üzerinden ayarlayabilirsin. Bu parametreleri ölçüm yapmadan rastgele değiştirme.

## 9. Ölçüm kontrol listesi

- [ ] VREF+ / VDDA gerçek değeri ölçüldü.
- [ ] ADC pini izin verilen giriş aralığında.
- [ ] Kaynak empedansı ve sample time birlikte değerlendirildi.
- [ ] Sabit giriş altında min/max/ortalama kaydedildi.
- [ ] Histogram gözlemlendi.
- [ ] Filtre öncesi ve sonrası değişim karşılaştırıldı.
- [ ] Offset/gain kalibrasyonu bilinen referansla yapıldı.
