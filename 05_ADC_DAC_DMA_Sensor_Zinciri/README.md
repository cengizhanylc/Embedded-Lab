# Module 05: ADC, DAC, DMA & Sensor Pipeline

**Platform:** STM32 NUCLEO-F401RE  
**Yaklaşım:** Bare-metal / register-level (HAL ve LL kullanılmaz)  
**MCU:** STM32F401RE – Cortex-M4

Bu modülün amacı, fiziksel bir analog sinyali doğru örneklemek, ADC verisini DMA ile CPU'nun her örneği kopyalamasına gerek kalmadan RAM'e aktarmak ve örnekleri güvenilir bir veri akışına dönüştürmektir.

> **Donanım notu:** STM32F401RE'de 12-bit ADC bulunur ancak dahili DAC çevre birimi yoktur. DAC konusu bu nedenle iki yaklaşımla ele alınır: TIM1 PWM + RC filtresiyle yaklaşık analog çıkış ve gerçek analog çıkış için harici MCP4921 SPI DAC sürücüsü.

## Öğrenme hedefleri

- Nyquist–Shannon örnekleme teoremini sensör bant genişliğiyle ilişkilendirmek.
- VREF, çözünürlük, LSB ve quantization kavramlarını hesaplamak.
- Sample-and-hold, giriş empedansı ve settling süresini anlamak.
- Sampling time, oversampling, averaging ve offset/gain kalibrasyonu uygulamak.
- DMA normal ve circular modlarını ayırt etmek.
- Timer TRGO ile ADC örnekleme anını deterministik hâle getirmek.
- Half-transfer / transfer-complete olaylarıyla blok işlemek.
- DMA buffer'ını kopyalamadan işleyen zero-copy veri akışı kurmak.
- ADC gürültüsünü histogramla gözlemlemek ve basit dijital filtre uygulamak.
- MCU ADC girişinden önce gereken analog front-end'i tasarlamak.

## Donanım ve pin eşlemesi

| İşlev | STM32 pini | NUCLEO-F401RE bağlantısı |
|---|---|---|
| ADC1 kanal 0 | PA0 | Arduino A0 / CN8 |
| PWM çıkışı | PA8 / TIM1_CH1 | Arduino D7 / PA8 (AF1) |
| MCP4921 CS | PA4 | Arduino A2 |
| MCP4921 SCK | PA5 / SPI1_SCK | Arduino D13 |
| MCP4921 SDI | PA7 / SPI1_MOSI | Arduino D11 |
| Sensör beslemesi | 3V3 | CN6 +3.3V |
| Ortak referans | GND | CN6 GND |

İlk ADC deneyi için 10 kΩ potansiyometrenin iki dış ucunu 3.3 V ve GND'ye, orta ucunu PA0/A0'a bağla. **PA0'a 5 V bağlama.** Sensör çıkışı ADC giriş aralığını aşmamalıdır. Gerçek sensör olarak çıkışı 0–3.3 V aralığında kalan bir analog sensör kullan; besleme, çıkış empedansı ve transfer fonksiyonunu datasheet'ten doğrula.

## Veri zinciri

```text
Analog Sensör
    │
    ▼
Koruma / Ölçekleme / Anti-aliasing / Buffer
    │
    ▼
PA0 ──► ADC1 (12-bit, Channel 0)
              ▲
              │ TIM2_TRGO (1 kHz)
              │
         TIM2 Update Event

ADC1->DR ──► DMA2 Stream 0, Channel 0
                         │
                         ▼
                 RAM Circular Buffer
                    [0 ... 127]
                    ├─ Half 0: 0 ... 63
                    └─ Half 1: 64 ... 127
                         │
                HT / TC interrupt
                         │
                         ▼
              Zero-copy block processing
                         │
             Histogram / IIR / Calibration
```

DMA örnekleri RAM'e taşır. CPU her ADC dönüşümünde register okumak zorunda değildir; DMA'nın tamamladığı buffer yarısını işler.

## Dosya yapısı

```text
05_ADC_DAC_DMA_Sensor_Zinciri/
├── README.md
├── docs/
│   ├── 01_ADC_Temelleri.md
│   ├── 02_Analog_Front_End.md
│   └── 03_DMA_Veri_Akisi.md
├── src/
│   ├── adc_polling.c
│   ├── adc_dma_timer_circular.c
│   ├── signal_processing.h
│   ├── signal_processing.c
│   ├── pwm_filtered_waveform.c
│   ├── mcp4921_spi_dac.h
│   └── mcp4921_spi_dac.c
└── tests/
    └── TEST_PLAN.md
```

Her `.c` dosyasındaki `main()` bağımsız örneğe aittir. Aynı firmware'e bütün örnekleri birden ekleme. `adc_dma_timer_circular.c`, `signal_processing.c` ile birlikte derlenmelidir. MCP4921 kaynakları yalnızca harici DAC kullanıldığında eklenir.

## Laboratuvar sırası

1. **ADC polling:** `adc_polling.c` ile PA0 girişini oku ve potansiyometreyi çevirirken ham kodu debugger'da izle.
2. **Timer + DMA circular:** `adc_dma_timer_circular.c` ve `signal_processing.c` dosyalarını birlikte derle. TIM2'nin 1 kHz TRGO tetiklemesini ve DMA buffer'ını gözlemle.
3. **Gürültü / filtre:** Sabit DC giriş altında min/max/ortalama ve `g_histogram` değerlerini incele. IIR filtre öncesi/sonrası değişimi karşılaştır.
4. **Waveform:** `pwm_filtered_waveform.c` ile PWM tabanlı yaklaşık analog sinyal üret. RC filtresi öncesi/sonrası ölç.
5. **Harici DAC:** MCP4921 kullanılıyorsa SPI sürücüsünü projeye ekle ve 0, orta ölçek, tam ölçek kodlarını doğrula.

## Temel hesaplamalar

12-bit ADC için 4096 seviye vardır. İdeal LSB:

```text
LSB = (VREF+ - VREF-) / 4096
```

VREF+ = 3.3 V ve VREF− = 0 V varsayılırsa ideal LSB yaklaşık 0.806 mV olur. Hassas gerilim hesabında gerçek VDDA/VREF+ ölçülmelidir.

Örnekleme frekansı için teorik koşul:

```text
f_sample > 2 × f_signal,max
```

ADC dönüşüm süresi:

```text
T_conversion = (T_sampling_cycles + 12) / f_ADCCLK
```

Örnekte 84 ADC cycle sample time ve 21 MHz ADC clock ile dönüşüm yaklaşık 4.57 µs sürer.

128 örnekli buffer ve 1 kHz örnekleme için buffer süresi 128 ms, her yarım buffer süresi 64 ms'dir. CPU ilgili yarım buffer'ı DMA tekrar üzerine yazmadan önce işlemelidir.

## Clock varsayımları

- SYSCLK = 84 MHz.
- APB1 prescaler = 2 ise TIM2 clock = 84 MHz.
- TIM2 PSC = 83 ve ARR = 999 ile 1 kHz update elde edilir.
- APB2 = 84 MHz ve ADC prescaler = /4 ise ADC clock = 21 MHz.

Clock tree farklıysa PSC/ARR ve ADC prescaler değerlerini yeniden hesapla. Örnekler bu clock ayarlarını sistemden otomatik tespit etmez.

## Derleme yaklaşımı

Kodlar `stm32f4xx.h` CMSIS cihaz başlığını kullanır; HAL/LL çağrısı içermez. Var olan STM32F401RE bare-metal/PlatformIO proje ayarlarında örnekleri tek tek derle. Bu klasör bağımsız bir PlatformIO proje iskeleti değildir.

## Geçme kriteri

- [ ] Analog giriş gerilim aralığı ve ADC referansı doğru.
- [ ] ADC ham kodu giriş gerilimiyle tutarlı değişiyor.
- [ ] Timer tetiklemesiyle sabit örnekleme aralığı elde ediliyor.
- [ ] DMA circular buffer düzenli doluyor; HT/TC olayları doğru.
- [ ] CPU örnekleri tek tek okumadan tamamlanmış bloğu işliyor.
- [ ] Histogram ve dijital filtre ölçümle doğrulanıyor.
- [ ] DMA block overrun sayacı beklenen koşullarda artmıyor.
- [ ] Analog front-end ve giriş koruması açıklanabiliyor.

## Teknik kaynaklar

- [STM32F401RE ürün sayfası ve DS10086 datasheet](https://www.st.com/en/microcontrollers-microprocessors/stm32f401re.html)
- [RM0368 – STM32F401 reference manual](https://www.st.com/resource/en/reference_manual/dm00096844-stm32f401xbc-and-stm32f401xde-advanced-armbased-32-bit-mcus-stmicroelectronics.pdf)
- [UM1724 – STM32 Nucleo-64 kart kullanıcı kılavuzu](https://www.st.com/resource/en/user_manual/dm00105823.pdf)

Özellikle RM0368'in ADC bölümü ve DMA2 request mapping tablosu incelenmelidir.
