# Module 04: Bare-Metal GPIO, Interrupts, Timers & PWM (STM32 / Cortex-M)

Bu depo, ARM Cortex-M4 (STM32F4) mimarisi üzerinde hiçbir soyutlama kütüphanesi (HAL/LL) kullanılmadan, doğrudan **Register-Level (Bare-Metal)** seviyede geliştirilmiş **Kesme (Interrupt)**, **Zamanlayıcı (Timer)**, **PWM** ve **Giriş Yakalama (Input Capture)** sürücülerini ve teknik dokümantasyonunu içerir.

Yol haritasının **Modül 4** standartlarına uygun olarak tüm zamanlama işlemleri deterministik (non-blocking) mimaride tasarlanmıştır.

---

## 📐 1. Matematiksel Temeller ve Formüller

### A. Timer Frekansı ve Periyot Hesaplama
Donanımsal bir zamanlayıcının (General Purpose Timer) ürettiği kesme frekansı $f_{\text{Interrupt}}$ şu denklem ile türetilir:

$$f_{\text{Interrupt}} = \frac{f_{\text{SYSCLK}}}{(\text{PSC} + 1) \times (\text{ARR} + 1)}$$

* $f_{\text{SYSCLK}}$: Timer birimine beslenen saat frekansı ($\text{Hz}$)
* $\text{PSC}$ (Prescaler): Frekans bölücü kütük değeri
* $\text{ARR}$ (Auto-Reload Register): Sayaç periyot kütük değeri

### B. PWM Duty Cycle (Sinyal Doluluk Oranı)
Output Compare modunda üretilen sinyalin doluluk oranı ($\%$):

$$\text{Duty Cycle (\%)} = \left( \frac{\text{CCR}}{\text{ARR} + 1} \right) \times 100$$

* $\text{CCR}$ (Capture/Compare Register): Karşılaştırma kütük değeri

### C. Input Capture Periyot ve Frekans Hesabı
İki yükselen kenar (Rising Edge) arasındaki zaman farkı $\Delta t$ ve sinyal frekansı $f_{\text{Signal}}$:

$$\Delta t = (\text{CCR}_2 - \text{CCR}_1) \times t_{\text{tick}}$$

$$f_{\text{Signal}} = \frac{1}{\Delta t}$$

* $t_{\text{tick}} = \frac{\text{PSC} + 1}{f_{\text{SYSCLK}}}$ (Sayacın 1 adım atma süresi)

---

## 🔑 2. Bare-Metal Register Haritası ve Şifre Çözücü

| Register / Bit | Açılımı | İşlevi / Mantıksal Karşılığı |
| :--- | :--- | :--- |
| **`SYSCFG->EXTICR`** | System Configuration EXTI Register | Hangi GPIO portunun hangi EXTI hattına bağlanacağını seçer. |
| **`EXTI->IMR`** | Interrupt Mask Register | EXTI kesme hatlarını aktif/pasif (unmask) yapar. |
| **`EXTI->FTSR`** | Falling Trigger Selection Register | Düşen kenar (Falling Edge) tetiklemesini aktif eder. |
| **`EXTI->PR`** | Pending Register | Kesme bayrağını tutar. `1` yazılarak temizlenir (Clear-by-write-1). |
| **`TIMx->PSC`** | Prescaler Register | Giriş clock sinyalini bölen donanımsal sayaç. |
| **`TIMx->ARR`** | Auto-Reload Register | Sayacın sıfırlanmadan önce çıkacağı maksimum değer. |
| **`TIMx->CCR`** | Capture/Compare Register | PWM eşik değeri veya yakalanan zaman damgası (Timestamp). |
| **`TIMx->DIER`** | DMA/Interrupt Enable Register | Timer kesmelerini (UIE - Update Interrupt) aktif eder. |
| **`TIMx->SR`** | Status Register | Timer kesme bayraklarını (UIF, CC1IF) barındırır. |

---

## ⚡ 3. Mimari ve Mühendislik Prensipleri

### 1. ISR (Interrupt Service Routine) Kuralları
1. **Kısa Süreli Çalışma:** ISR içerisinde döngü, karmaşık hesaplama ve bekleme yapılamaz.
2. **`delay()` Yasağı:** Kesme fonksiyonlarında blocking delay fonksiyonları kilitlenmeye (Deadlock/Hang) sebep olur.
3. **Pending Bit Clear:** Kesme bayrağı (`EXTI->PR` veya `TIMx->SR`) temizlenmezse CPU ISR'den çıkamaz.
4. **`volatile` Değişkenler:** ISR ve main döngüsü arasında paylaşılan tüm değişkenler `volatile` niteliği ile tanımlanır.

### 2. Debounce (Mekanik Sıçrama) Yönetimi
Mekanik butonlardaki $5-20\text{ ms}$ süren ark titreşimleri yazılımsal **Timestamp (Zaman Damgası)** kontrolü ile çözülmüştür:

$$\Delta t_{\text{press}} = t_{\text{current}} - t_{\text{last\_press}} > 50\text{ ms}$$

### 3. Non-Blocking Zamanlama ve Jitter Önleme
`delay_ms()` yerine SysTick tabanlı $1\text{ ms}$ tick yapısı ve `millis()` fonksiyonu kullanılarak işlemcinin deterministik çalışması sağlanmıştır.

---

## 📊 4. Modül Laboratuvarları Özet Tablosu

| Dosya Adı | Modül | Açıklama |
| :--- | :--- | :--- |
| `exti_debounce.c` | **Lab 4.1** | EXTI13 dış kesmesi, NVIC önceliklendirmesi ve yazılımsal debounce. |
| `timer_systick.c` | **Lab 4.2** | SysTick ve TIM2 ile kilitlenmeyen (non-blocking) zamanlayıcı altyapısı. |
| `pwm_signal.c` | **Lab 4.3** | TIM1 CH1 ile $\%25-\%75$ değişken Duty Cycle PWM üretimi. |
| `input_capture.c` | **Lab 4.4** | TIM3 CH1 Input Capture ile dış sinyallerin periyot ve frekans ölçümü. |

---

## 🚀 5. Derleme ve Yükleme

### Gereksinimler
* Toolchain: `arm-none-eabi-gcc`
* Build System: PlatformIO / Make
* Hardware: STM32F4 Nucleo-64 (STM32F401RE / STM32F411RE)

### Derleme Komutu
```bash
pio run