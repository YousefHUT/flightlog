# Kararlar

Her kararda ne seçildiği ve nedeni yazar.

**DataFlash formatı.** ArduPilot'un kendi log formatı.
Kendini tanımladığı için tek okuyucu farklı sürümlerin loglarını okuyabiliyor.

**C++17, çalışma zamanında dış kütüphane yok.** Yalnızca testler Catch2 kullanır.
Kurulum tek derleme adımı kalıyor ve bağımlılık güncellemesi gerekmiyor.

**Tek geçişte akan okuma.** Log belleğe alınmaz.
Bellek kullanımı log boyutundan bağımsız; aynı arayüz canlı veriyi de okuyabilir.

**Baytları kaydırarak birleştirme.** Belleği doğrudan sayı tipine çevirmek yerine.
Hizalama hatası olmuyor ve sonuç bilgisayarın bayt sırasına bağlı kalmıyor.

**Ölçekte çarpma değil bölme.** `1234 / 100`, `1234 * 0.01` değil.
0.01 ikili sistemde tam yazılamadığı için çarpma son basamakta fark yaratabiliyor; pymavlink de bölüyor.

**Bozuk veri istisna değil.** Okuyucu atlar ve sayar, komut uyarı yazar.
Kaza logları çoğunlukla yarım kalır; en çok onların okunabilmesi gerekir.

**FMT'nin kendi tanımı sabit.** Logdaki yeniden tanımlama yok sayılır.
Tek bir bozuk kayıt logun geri kalanını okunmaz yapamasın.

**Bulunamayan değer boş kalır.** Sıfır yazılmaz.
"GPS kilidi yoktu" ile "hiç hareket etmedi" farklı şeylerdir.

**Mesafede 1 metre eşiği.** Son kabul edilen noktaya daha yakın noktalar atlanır.
Duran araçtaki küçük GPS oynamaları mesafe gibi birikmesin; yavaş hareket ise birikip sayılıyor. GPS'in bir metreden
büyük, yavaş kaymaları yine de mesafeye eklenir.

**İlk çalışan sensör.** Çift GPS veya bataryada, geçerli ölçümü ilk veren kullanılır, diğerleri yok sayılır.
İki GPS'in noktaları karışırsa mesafe her adımda aralarındaki uzaklık kadar şişer.

**Yalnızca uçuş sırasındaki veri.** Özet değerleri arm ile disarm arasından alınır.
Yerde açıkken okunan 0,03 V ya da aracı sahaya taşırken geçen yol uçuşa ait değildir.

**Kayıp arm mesajı.** Logdaki ilk arm bilgisi disarm ise, ondan önceki kesintisiz kayıt uçuş sayılır.
ArduPilot varsayılan ayarda logu arm ile açıyor ve arm mesajının kendisi loga giremiyor. İlk arm denemesi reddedilirse
kısa bir kayıt oluşup susuyor; 2 saniyeden uzun boşluktan önceki kayıt bu yüzden uçuşa katılmıyor. Üç durum da SITL'de
denendi.

**Mesajın ardından başlık aranır.** Bir mesajın bittiği yerde `A3 95` yoksa mesaj atlanır (FMT hariç).
Bozulma mesajın içinde başlamış olabilir. pymavlink bu mesajı kabul ediyor; bizde tek bozuk blok 29.900 km mesafe
gösterebiliyordu. Bedeli, bozulmadan hemen önceki sağlam bir mesajı kaybetmek.

**Eski sürümlerin adları.** `CURR`, `TimeMS` ve `APM:Copter` de tanınır.
2014 loglarında voltaj tam sayı santivolttur ve GPS'in `TimeMS` alanı aracın değil GPS haftasının saatidir. İkisi de
gerçek loglarla denenirken bulundu; yalnızca alan adını eklemek 11,7 V yerine 1172 V gösterirdi.

**Genel rapor yapısı.** Sabit alanlı bir `Summary` sınıfı yerine satır listesi.
Yeni analiz eklemek yazıcılara dokunmayı gerektirmiyor.

**pymavlink referansı repoda.** Test sırasında çalıştırılmaz.
C++ testleri Python kurulumu istemiyor, referans da kendiliğinden değişmiyor.

**SITL logunda bilgisayar kimliği silinir.** Simülatör `/etc/machine-id` değerini loga yazıyor.
Herkese açık bir logda kalıcı bir bilgisayar kimliği bulunmamalı.
