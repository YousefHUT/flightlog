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
Yerde duran araçta GPS gürültüsü mesafe gibi birikmesin; yavaş hareket ise birikip sayılıyor.

**İlk görülen sensör.** Çift GPS veya bataryada diğerleri yok sayılır.
İki GPS'in noktaları karışırsa mesafe her adımda aralarındaki uzaklık kadar şişer.

**Genel rapor yapısı.** Sabit alanlı bir `Summary` sınıfı yerine satır listesi.
Yeni analiz eklemek yazıcılara dokunmayı gerektirmiyor.

**pymavlink referansı repoda.** Test sırasında çalıştırılmaz.
C++ testleri Python kurulumu istemiyor, referans da kendiliğinden değişmiyor.

**SITL logunda bilgisayar kimliği silinir.** Simülatör `/etc/machine-id` değerini loga yazıyor.
Herkese açık bir logda kalıcı bir bilgisayar kimliği bulunmamalı.
