# DMA Veri Akışı: Normal, Circular ve Zero-Copy

## 1. DMA neden kullanılır?

CPU her ADC dönüşümünde data register'ı okuyup RAM'e yazabilir. Örnekleme hızı ve veri miktarı arttıkça bu yaklaşım gereksiz CPU iş yükü ve jitter oluşturur. DMA, çevre birimi ile RAM arasında aktarımı CPU'nun her örneği kopyalamasına gerek kalmadan gerçekleştirir.

```text
Timer event → ADC conversion → ADC data register
                                  │ DMA request
                                  ▼
                             DMA controller
                                  │
                                  ▼
                              RAM buffer
```

## 2. DMA stream ve channel

STM32F401 ailesinin RM0368 reference manual belgesindeki DMA2 request mapping tablosuna göre ADC1 isteği DMA2, Channel 0, Stream 0 veya Stream 4 üzerinden yönlendirilebilir. Bu laboratuvarda **DMA2 Stream 0 / Channel 0** seçilmiştir. Eşleme başka STM32 ailelerine otomatik taşınamaz.

## 3. Normal mode

Normal modda `NDTR` kadar transfer tamamlanınca DMA stream aktarımı durdurur.

- Transfer sayısı `NDTR` ile belirlenir.
- Transfer complete olayı oluşur.
- Stream yeniden başlatılmadan aynı buffer'a yeni blok aktarımı başlamaz.
- Bir defalık örnek toplama veya paket alma için uygundur.

Örnek: Bir olaydan sonra 256 ADC örneği topla, DMA transfer complete interrupt ile CPU'ya haber ver, analiz et ve yeni transfer başlat.

### Register seviyesinde normal mode farkı

Mevcut circular örnekte `DMA2_Stream0->CR` içindeki `CIRC` biti (bit 8) 1 yapılır. Tek seferlik transfer için bu bit 0 bırakılır ve `NDTR` istenen örnek sayısıyla başlatılır:

```c
DMA2_Stream0->CR &= ~(1U << 8U); /* CIRC = 0: normal mode */
DMA2_Stream0->NDTR = sample_count;
```

Normal modda transfer-complete sonrasında stream donanım tarafından durdurulur; yeni ölçüm penceresi için stream devre dışı durumdayken bayraklar temizlenmeli, adres/sayaç ayarları yapılmalı ve stream yeniden etkinleştirilmelidir. Timer tetiklemesi de aynı pencere boyunca çalışacak şekilde başlatılıp durdurılmalıdır. ADC DMA istekleri için `DMA` ve `DDS` bitlerinin davranışı seçilen transfer uzunluğuna göre RM0368'den doğrulanmalıdır.

## 4. Circular mode

Circular modda DMA `NDTR` sıfıra ulaştığında bellek adresini ve transfer sayacını yeniden yükleyerek aktarımı devam ettirir.

- HT (half-transfer): Buffer'ın ilk yarısı dolduğunda oluşur.
- TC (transfer-complete): Buffer'ın ikinci yarısı dolduğunda oluşur.
- CPU, DMA'nın o sırada yazmadığı tamamlanmış yarımı işlemelidir.

128 elemanlı buffer için:

```text
DMA yazma sırası:
[ 0 ... 63 ] → [ 64 ... 127 ] → tekrar [ 0 ... 63 ]

HT: İlk 64 örnek tamamlandı.
TC: Sonraki 64 örnek tamamlandı.
```

## 5. Timer-triggered ADC

ADC'yi yazılımla veya ana döngüden başlatmak örnekleme aralıklarında jitter oluşturabilir. Timer update olayı ADC regular conversion için harici tetik kaynağı seçildiğinde örnekleme anı donanım tarafından belirlenir.

Bu örnekte:

- TIM2 clock: 84 MHz varsayımı.
- PSC = 83 → sayaç tick frekansı 1 MHz.
- ARR = 999 → update olayı 1 kHz.
- TIM2_TRGO → ADC1 regular conversion external trigger.
- ADC1 dönüşüm tamamlandığında DMA2 Stream 0'a istek gönderir.

TIM2 clock değeri APB1 prescaler yapılandırmasına bağlıdır. Clock tree değişirse yeniden hesapla.

## 6. Zero-copy yaklaşımı

Zero-copy, DMA'nın doldurduğu buffer'daki veriyi ikinci geçici buffer'a kopyalamadan doğrudan tüketmektir.

1. DMA ilk 64 örneği `g_adc_buffer[0..63]` alanına yazar.
2. HT interrupt ilk bloğun hazır olduğunu işaretler.
3. DMA ikinci yarıyı doldururken CPU ilk yarıyı doğrudan `Signal_ProcessBlock()` fonksiyonuna verir.
4. TC interrupt ikinci yarının hazır olduğunu işaretler.
5. CPU ikinci yarıyı işler.

Pointer'ı doğrudan işlemek RAM kopyasını ortadan kaldırır; ancak veri sahipliği ve zamanlama disiplinini zorunlu kılar. CPU aynı yarım buffer'ı DMA yeniden yazmaya başlamadan önce işlemelidir.

## 7. Overrun ve yarış koşulları

CPU bir bloğu zamanında işleyemezse DMA aynı bölgeyi yeniden yazabilir. CPU bu sırada okuma yaparsa karışık örnekler elde edebilir. Örnek, aynı buffer yarısı hâlâ hazır veya işleniyor olarak işaretliyken yeniden tamamlanırsa `g_dma_block_overrun_count` sayacını artırır.

`volatile` kullanımı DMA ile RAM arasında cache coherency sağlamaz; yalnızca derleyici erişimlerini görünür kılar. Cortex-M4 tabanlı STM32F401'de data cache bulunmadığından bu örnekte D-cache invalidation/clean adımı yoktur. Cache'li MCU'lara taşırken DMA buffer hizalaması ve coherency ayrıca ele alınmalıdır.

## 8. CPU yükü

DMA her örneğin CPU tarafından okunması ihtiyacını azaltır; CPU'nun sıfır iş yaptığı anlamına gelmez. Blok işleme, filtre, kalibrasyon, haberleşme ve hata yönetimi hâlâ CPU işidir. Örnekleme hızı arttıkça blok başına işlem süresi azalır; buffer boyutu, gecikme ve RAM kullanımı birlikte değerlendirilmelidir.

## 9. Kontrol edilecek register'lar

| Register | Kontrol |
|---|---|
| `TIM2_PSC`, `TIM2_ARR` | Örnekleme frekansı |
| `TIM2_CR2.MMS` | Update event'in TRGO seçilmesi |
| `ADC1_CR2.EXTSEL/EXTEN` | Harici tetik kaynağı ve kenar |
| `ADC1_CR2.DMA/DDS` | ADC DMA istekleri |
| `DMA2_S0CR` | Channel, CIRC, MINC, PSIZE/MSIZE ve interrupt enable |
| `DMA2_S0NDTR` | Kalan transfer sayısı |
| `DMA2_S0PAR` | ADC data register adresi |
| `DMA2_S0M0AR` | RAM buffer başlangıç adresi |
| `DMA2_LISR` | HT, TC ve transfer hata bayrakları |
