# Modül 5 – Test Planı ve Ölçüm Kaydı

Bu laboratuvar yalnızca kod derleyerek tamamlanmış sayılmaz. Fiziksel ölçüm, debugger gözlemi ve test sonuçları kaydedilmelidir.

## Test 5.1 – ADC giriş aralığı

**Kurulum:** 10 kΩ potansiyometre; dış uçlar 3.3 V/GND, orta uç PA0.

| Kontrol | Beklenen |
|---|---|
| Giriş GND'ye yakın | ADC kodu sıfıra yaklaşır |
| Giriş yaklaşık VREF/2 | ADC kodu yaklaşık 2048 |
| Giriş VREF'e yakın | ADC kodu 4095'e yaklaşır |
| Giriş 0–VREF aralığında | Kod monoton değişir |

Gerilim kaynağı, VREF ve ADC doğruluğu nedeniyle tam kod eşleşmesi beklenmemelidir. Giriş MCU sınırlarını aşmamalıdır.

## Test 5.2 – Timer-triggered sampling

- [ ] TIM2 clock ağacı 84 MHz varsayımıyla doğrulandı.
- [ ] PSC=83, ARR=999 ayarlandı.
- [ ] TIM2 TRGO update event seçildi.
- [ ] Örnekleme frekansı ölçümle 1 kHz olarak doğrulandı.
- [ ] ADC dönüşüm süresi 1 ms tetikleme aralığından kısa.

## Test 5.3 – DMA circular buffer

Debugger üzerinden kontrol et:

- `DMA2_Stream0->NDTR`: circular transfer sırasında tekrar yüklenir.
- `DMA2_Stream0->PAR`: `ADC1->DR` adresini gösterir.
- `DMA2_Stream0->M0AR`: `g_adc_buffer` adresini gösterir.
- `g_adc_buffer[]`: PA0 girişine göre 0–4095 arasında değişir.
- HT ve TC bayrakları sırayla oluşur.
- `g_dma_error` sıfır kalır.
- `g_dma_block_overrun_count` normal çalışma koşulunda artmaz.

## Test 5.4 – Gerçek sensör

- [ ] Sensör besleme aralığı datasheet'ten kontrol edildi.
- [ ] Sensör çıkışının minimum/maksimum gerilimi ölçüldü.
- [ ] Ortak GND bağlantısı yapıldı.
- [ ] Sensör çıkışı ADC giriş aralığında.
- [ ] Sensör sabit koşuldayken ortalama ve histogram kaydedildi.
- [ ] Sensör koşulu değiştirildiğinde ADC çıktısının beklenen yönde değiştiği görüldü.

## Test 5.5 – Histogram ve filtre

| Ölçüm | Kayıt |
|---|---|
| Sensör / giriş tipi | |
| Ölçülen DC gerilim | |
| VREF/VDDA | |
| Ham minimum | |
| Ham maksimum | |
| Ham ortalama | |
| Histogramın baskın bin'i | |
| Filtrelenmiş ADC kodu | |
| Filtre öncesi/sonrası salınım | |

Sabit girişte histogramın tek bir koda sıkışması şart değildir. Analog gürültü ve referans dalgalanması komşu kodlarda dağılım oluşturabilir.

## Test 5.6 – PWM waveform

- [ ] PA8 / TIM1_CH1 PWM çıkışı gözlendi.
- [ ] PWM taşıyıcı frekansı yaklaşık 20 kHz.
- [ ] LUT güncelleme hızı 1 kHz.
- [ ] 32 örnekli tablo nedeniyle temel dalga frekansı yaklaşık 31.25 Hz.
- [ ] RC filtresi öncesi ve sonrası sinyal karşılaştırıldı.
- [ ] Filtreli çıkışın gerçek DAC kadar düşük distorsiyonlu olmadığı raporlandı.

Deney için başlangıç RC filtresi: 3.3 kΩ seri direnç ve çıkış düğümünden GND'ye 100 nF kondansatör (yaklaşık 482 Hz kutup). Değerleri gereken dalga bant genişliğine göre yeniden tasarla.

## Test 5.7 – MCP4921 harici DAC (opsiyonel)

- [ ] VDD ve VREF doğru bağlandı.
- [ ] STM32 ve DAC arasında ortak GND var.
- [ ] PA4 CS, PA5 SCK ve PA7 MOSI bağlantıları doğrulandı.
- [ ] LDAC davranışı datasheet'e göre tanımlandı.
- [ ] `0`, `2048`, `4095` kodları gönderildi.
- [ ] DAC çıkış gerilimi beklenen şekilde değişti.

## Sonuç

**Geçme kriteri:** Analog sinyalin timer tarafından belirlenen sabit aralıkla alınması, DMA circular buffer'a CPU'nun her örneği kopyalamasına gerek kalmadan aktarılması ve tamamlanmış blokların zamanında işlenmesi gösterilmelidir.

| Tarih | Donanım | Test | Sonuç / Gözlem |
|---|---|---|---|
| | NUCLEO-F401RE | | |
