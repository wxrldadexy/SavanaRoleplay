## v0.43 — Telefon kamerası (staging)

- omp-cef v1.4.2 kaynak kodu yerleşik oyun karesi yakalama API'sini içerir. Savana fotoğrafı yalnızca oyuncunun açık deklanşör işlemi ve sunucunun kadraj onayıyla alır; tek kareyi cihazdaki galeriye kaydeder. Süre aşımı, telefon kapanışı ve sayfadan çıkış aboneliği sonlandırır. 
- Ön/arka kamera kullanılır; manuel F8 seçeneği korunur. Otomatik çekim 4 saniyede, manuel 8 saniyede kadrajı geri yükler. SA-MP istemcisinde gerçek görüntü kalitesi henüz doğrulanmamıştır.
- Fotoğraflar yerel galeride (en fazla 12) saklanır. Sunucuya gönderilmez; ortak medya paylaşımı ayrıca yetkilendirilmiş medya sunucusu gerektirir. Şema 42 değişmedi.
- Yeni Actions çıktısı: SavanaRoleplay-v0.43-Windows.

## v0.42 — Özel iş yeri temizliği

- Özel iş yerlerinde ürün stoklama, tedarik, ürün fiyatlandırma, satış ve eski devlete geri satış işlemleri kaldırıldı. Mülk satın alma, kilit, giriş noktası, $100–$500 giriş ücreti, 5 dakika tekrar giriş ve kasa çekme korunur.
- Yeni oluşturma komutu: `/isyeriolustur 25000 3 Savana Lounge` (fiyat, interior, isim). Ürün türü parametresi ve `/isyeritur` kaldırıldı.
- Devlet marketleri, ürün stokları ve alışveriş işlemleri değişmedi. Şema 42 eski ürün alanlarını sadece tarihsel veri olarak muhafaza eder; uygulama bunları okumaz/yazmaz. Güncellemeden önce MariaDB yedeği alın.
- v0.41 derlemesindeki dört Pawn uyarısı için kaynak düzeltmeleri; derleme uyarı kontrolü korunur.

Aşağıdaki eski sürüm notları tarihsel bilgidir; özel iş yeri stok ve satış açıklamaları artık geçerli değildir.

# Savana Roleplay • v0.40-dev
Orijinal Los Santos hard roleplay gamemode temeli. Günümüz, Türkçe, whitelist.
Bu geliştirme sürümüdür; üretim ortamına hazır olduğu iddia edilmez.

## v0.31–v0.40 • Şehir sistemleri ve beta hazırlığı

- Birlik kasası: /birlikkasa, /birlikyatir miktar, /birlikcek miktar (lider), /birlikprofil ID kategori aciklama (yönetici; 1 legal, 2 kurgusal illegal, 3 kamu). İşlem geçmişi, sunucu tarafı yetki ve atomik bakiye kontrolü.
- Araç: servis noktasında /aracboya 0-5 ($350), /jant 0-4 ($450); motor kapalı, kendi aracı. /mekanikgorev, /tamirteklif oyuncuID, /tamirkabul veya /tamirred (30 sn, $250; çalışana $200, belediyeye $50).
- Telefon İlanlar: tek aktif ilan, 24 saat, $50, numarayla mesaj, kendi ilanını kaldırma. Metin UTF-8.
- Aksesuar: mevcut kategorilere ek şapka, gözlük, maske ve saat modelleri; önceki satın alımlar korunur.
- Trafik: görevli polis /trafikceza ID 1/2/3 (1/2/4 puan, $100/200/400), 12 puanda 24 saat ehliyet askısı. /trafik; LSPD yakınında /trafikode. /araccek runtime araç ID (son 5 dk ağır ihlal kaydı ve boş araç); sahibi borcu ödeyip /aracbirak kalıcı araç ID ($500). /ucp panelinde kalıcı araç ID ve çekilme durumu.
- Belediye: mevcut ekonomik vergiler ve yeni şehir hizmet bedelleri kasaya işlenir; /belediye; yönetim /belediyebutce birlikID miktar (kamu birliği, kayıtlı tahsis).
- Whitelist: girişte parola doğrulamasından sonra bekleyen hesap RP başvurusu doldurur. Yerel sunucu yöneticisi UCP_Yonet.cmd ile başvuruları görüntüler, onaylar veya reddeder. Oyuncu /ucp veya /sehir ile kendi karakter/hesap, trafik, para, araç durumunu görür. Bu ayrı, herkese açık bir web UCP değildir.
- Şema 29 eklemeli geçiş; eski local-data yedeği alınmalıdır. CEF istemci v1.4.2 değişmez. Mobilya, kumarhane, eğlence, dövme ve berber kapsam dışıdır. Açık beta yayını değil, test sürümüdür.

### v0.40 iki oyunculu test
1. Birlik oluşturma, kategori, lider/üye kasa yetkisi; eşzamanlı yatırma/çekmede para toplamı.
2. Boya, jant, yeniden girişte ve sunucu yeniden başlatmada kalıcılık; mekanik teklif, kabul/ret, uzaklık, yetersiz para, çift ödeme engeli.
3. İki telefonda ilan listesi, Türkçe metin, mesaj açma, kendi ilanını silme, ikinci ilan ve yetersiz para engeli.
4. Aksesuar satın alma, takma, konum ayarlama ve eski aksesuarların korunması.
5. Trafik ceza puanı, borç, askı, aracı çekme, borç ödeme ve teslim; yetkisiz oyuncu engeli, yeniden başlatma.
6. Belediye vergi geliri, kamu birliği tahsisi; kasa ve banka toplamları.
7. Yeni hesap başvuru, onay/ret, eski onaylı hesap, /ucp yalnız kendi verileri; ESC ile kapanış.
8. 30-60 dakika eşzamanlı CEF kullanımında FPS, ping, hata logları, restart sonrası kayıtlar.

## v0.24–v0.30 • Kapalı beta geliştirme paketi

- v0.24: ruhsatlı ekipman devri, seri numarasının korunması, ev ve araç deposunda silah/mühimmat, sanal şarjör ve /sarjor. Karakter başına ve depo başına bir seri; depo mühimmatı en fazla 100. Yere bırakma yok.
- v0.25: tamamen kurgusal kayıt dışı atölye; koordinat (2491, -2117, 13.55), Y veya /atolye. Bankadan $120 malzeme, 60 saniye paket hazırlama, $180 satış. Test fiyatları; üretim tarifi yok.
- v0.26: /ustara ID, /cezakes ID miktar (1–3000, son sicil kaydı başına bir kez), /silahaelkoy ID. Görevli polis ve yakın kelepçeli hedef; ceza karakolda. Önceki tutuklama/kelepçe/sicil sistemi korunur.
- v0.27: All Saints Medical Services birliği; /birlikliste ile ID, yönetici /birlikata ile üyelik. Hastanede /saglikgorev ve /ambulans; dışarıda yaralı /112, /112iptal; sağlık görevlisi /112kabul ID, /ilkyardim ID, /112birak. İlk yardım 20 can, normal 120 saniye ve 5 dakikalık hastane tedavisi korunur. Ambulans geçici.
- v0.28: /destek, /rapor, /raporlar ve /admin destek sekmesi; aktif tek talep, Türkçe metin, üstlenme, çözüm veya sıraya iade. Yönetici bekleyen/üstlenilen kayıtları yönetebilir.
- v0.29: mevcut ekonomi turunda üçe bölünmüş ekipman tutarlılığı kontrolü, düzeltme ve sınırlı log; otomatik ban yok. /performans yalnız yetkili; son pencerenin ekonomi turu ölçümleri, toplam CPU/FPS değildir.
- v0.30: eklemeli şema 28, transaction ve CEF testleri, önceki sistemler korunur. Eski local-data klasörünü yedekleyin. CEF istemci v1.4.2 korunur. Gerçek istemci, iki oyunculu test ve uzun süreli yük testi gerekir.

## v0.23.1 • Optimizasyon ve hata düzeltme

- Meslek araçları ve kalıcı araçlar: runtime ID eşlemesi, doğrulanan tek adımlı sahip/slot araması. Meslek parkında her araç bir kez örneklenir. Rota ve ödüller değişmedi.
- Taksi: çağrı tek taramada dağıtılır, telefon yanıtı tekrarlanmaz; sabit alma noktası ve boş taksimetre için gereksiz CEF güncellemesi yapılmaz. Yolcu biniş/iniş durumları anında işlenir, ara biniş animasyonu çağrıyı iptal etmez. Sayaç tarifesi, limit ve atomik ödeme korunur.
- Polis: kelepçeli hedef için envanterden bağımsız yakınlık kontrolü; sadece tutuklu/kelepçeli oyuncular periyodik kontrol edilir. Başarısız tahliye yazısı için 5 saniye yeniden deneme aralığı.
- Birlik: taze davet ve oturum kontrolü, panel yenileme hız sınırı, yanıt yoksa yeniden deneme ve ESC ile kapatma; yönetim yetkisi yalnızca gereken komutlarda sorgulanır.
- Şema 27 korunur; veri silinmez, ilave göç ve CEF istemci güncellemesi gerekmez.

## v0.23 • Meslekler, birlikler ve polis

- Taksi: telefon uygulamasından çağrı; gerçek şoför /taksiliste ve /taksikabul ID ile alır. Gerçek yolcu bindiğinde taksimetre çalışır. Açılış $10, km $15, bekleme $2/dk, üst sınır $500. Ücret banka hesapları arasında aktarılır. /taksibitir veya /taksiiptal.
- Diğer meslekler: görev noktasında Y ile çalışma başlatılır ve süre dolunca Y ile tamamlanır. İş aracı, sürücü ve konum doğrulanır.
- Birlik: /birlik, /birlikolustur 1/2 isim, /birlikata oyuncuID birlikID rutbe, /birlikliste, /birlikdavet, /birlikkabul, /birlikred, /birlikrutbe, /birlikcikar, /birlikayril, /birlikchat. LSPD varsayılan birlik ID 1. Yönetim panelinden Birlik ve polis açılabilir.
- Polis: /polisgoto (yönetici), /gorev (karakolda), /kelepce ID, /kelepceac ID, /sucekle ID puan neden, /sicil ID, /tutukla ID dakika, /cezam, /hapissal ID (yönetici). Geçici izole LSPD iç mekânı kullanılır. Ceza en fazla suç puanı x 5 dakika ve 30 dakika.
- Veri şeması 27. 025–027 eklemeli geçişleri; eski local-data klasörünü koruyun ve önceden yedekleyin.

## v0.20.1 • Dinamik iş yeri ve bakım

- Şema 24: önceki üç işletmenin ID, sahip, stok, kasa ve fiyat kayıtları korunur. Konum, isim, ürün türü ve interior veritabanından yüklenir. 128 aktif işletme sınırı, artan kalıcı ID'ler; silme arşivleme şeklinde ve yalnız sahipsiz, boş işletmeler için.
- Yöneticiler: `/isyeriolustur fiyat [tur interior isim]` (ör. `/isyeriolustur 25000 1 1 Savana Market`), `/isyeriliste [sayfa]`, `/isyerigoto ID`, `/isyeribilgi ID`, `/isyeriduzenle ID`, `/isyerifiyat ID fiyat`, `/isyeriisim ID isim`, `/isyeriinterior ID preset`, `/isyeritur ID tur`, `/isyerisahip ID oyuncuID`, `/isyerikonum ID`, `/isyerisil ID`. /admin İş yerleri sekmesi de aynı komutları kullanır. İsim 3–40 ASCII karakter; tür 1 su, 2 hamburger, 3 bandaj; interior 0 dış mekân, 1 market, 2 mağaza, 3 küçük oda. Önceki üç eski işletme dış mekân olarak korunur. Interior/tür değişimi sahipsiz işletmelerle sınırlıdır; sahip değişimi boş kasa/stok gerektirir.
- İçeride Y kapıya yakınken dışarı çıkar, başka noktada yönetim/alışveriş panelini açar. İşletmeler ayrı virtual world kullanır; konum kayıtları bunları kabul eder. Satılık marker yeşil, sahipli marker bilgi simgesi; etiket yakın mesafede görünür. Satışta kasa ve interior boş olmalı; kalan stok devlete geçer (önceki davranış).
- Tek başlangıç yüklemesi, önbellekten CEF snapshot; değişiklikte sadece ilgili marker/izleyiciler yenilenir. İşlem başına SQL transaction, kilitli satır, para/ürün doğrulamaları korunur. Aynı sürümde geçmiş DDL/seed tekrar çalıştırılmaz, sadece gerekli şema yükseltmesi yapılır; telefon sohbetleri çift yönlü bileşik indekslerden yararlanır. Borç/para, admin ve mesaj geçmişi silinmez.
- Yeni şema için local-data yedeği alın. CEF v1.4.2 değişmez. Gerçek istemci, interior geometrisi, iki oyunculu senkronizasyon ve gerçek sunucu yükü testleri gereklidir.

## v0.20 • Ekonomi, iş yerleri, meslekler

- İlk envanter görünümü ancak eşya + anahtar + yetkili depo/bagaj verisi birlikte geldikten sonra çizilir. Depo okuma başarısızsa menü kapanır; normal envanter gibi yanlış görünmez.
- Galeri 48 ms başlık güncellemeleri arasında istemcide kamera interpolasyonu kullanır. Binco aynı yüksek frekanslı gönderimde sadece değişen açıları uygular, karakteri döndürmeye devam eder. Gerçek 0.3DL istemcide akıcılık ve kamera geometrisi test edilmeli.
- Meslek merkezinde Y: kamyon, çöp, kargo, otobüs, balıkçılık ve taksi. İlk sürüm ortak dört duraklı rota, geçici meslek araçları, banka kazancı, bitirme/iptal/yaralanma/bağlantı kesilmesi temizliği. Balıkçılık yaya durak, taksi simüle güzergâh (gerçek yolcu/NPC veya balık modeli henüz yok). /meslekiptal. Rotayı oyun içi test edin.
- Devlet marketleri korunur. Üç ayrı satın alınabilir özel iş yeri (su, hamburger, bandaj); sahip bankadan alış, tedarik, fiyat ayarlama, kasa çekme ve devlete %60 geri satış; diğer oyuncular stoktan bankayla alışveriş yapar. Satış vergisi %5 (tam dolar aşağı yuvarlanır), fiyata dahil. Kasa boş olmadan satış yok; satışta kalan stok devlete geçer.
- /ekonomi: 60 dakika bağlı ve oynanabilir karakter süresi, $300 brüt payday; meslek ve payday %10 vergi. Yaralı/tedavide, sınavda ve çevrimdışı süre sayılmaz. AFK algılaması henüz yok. Kazanç ve vergi kaydı işlemin SQL transaction'ında; ilerleme periyodik ve çıkışta kaydedilir.
- Yönetici test komutları: /meslekgoto, /isyerigoto 1-3, /paydaytest (yetkili kendi karakterinin paydayını yaklaşık 5 saniyeye getirir, audit kaydı).
- Şema 23 eklemeli, CEF istemci v1.4.2 aynı. local-data yedeği alın; gerçek iki oyunculu test zorunlu.

## v0.17.1 • Bakım ve performans

- Konum kayıtları 60 saniyelik süre korunarak oyuncu ID'sine göre saniyelere dağıtılır. Kapanışta tüm aktif konumlar kaydedilir. Geçersiz konumda bile paket başına değil saniyede en çok bir otomatik yakalama yapılır.
- Aktif sürücünün aracı doğrudan güncellenir; diğer araçlar önceki gibi beş saniyede bir kontrol edilir. Mesafe karekökü sadece çalışan motorla ölçülen sürüşte hesaplanır. Yakıt formülü ve kayıt sınırları korunur.
- İhtiyaç ve sağlık kayıtları aynı anda giren oyuncular için 30 saniyelik pencereye yayılır; yaralanma sayacı ve tedavi kontrolleri saniyelik kalır.
- CEF HUD ve telefon, aynı metin/görünürlük değerini gereksiz yere tekrar yazmaz. Yeni tarayıcı, yeni istemci dosyası veya şema değişimi yoktur.
- SQL para/eşya/anahtar/mühimmat işlemlerinin otoritesi ve atomik işlemleri değiştirilmedi. Silah sistemi için geliştirme ertelendi; mevcut sistem silinmedi.
- Sonraki yük testinde ölçülecek: yoğun mesaj trafiğinde okuma sorguları, eşya işlemlerindeki senkron SQL gecikmesi, çok oyunculu NPC/CEF kaynak tüketimi. Ölçüm olmadan DB önbelleği veya timer birleşimine geçilmeyecek.

## v0.17 • Yakıt ve araç bakımı

- Dört istasyonda mevcut araç CEF menüsünün Araç İşlemleri bölümünden %10, %25 veya dolu depo alınır ($2 / yüzde birimi). Tamir ücreti $250; motor kapalı, araç duruyor ve istasyona yakın olmalı. Araç sağlamken ücret alınmaz.
- Yakıt sürüş mesafesi ve çalışan motorla azalır; sıfırda motor kapanır. Aynı pasif HUD'da sürücü hızı/yakıt/motor görünür, inince gizlenir.
- Yalnız yönetici: `/yakitayarla ID 0-100` (hedef kendi aracında durmuş sürücü), /admin panelinde de mevcut.
- Şema 22 otomatik uygulanır. CEF kaynak etiketi ve istemci sürümü değişmez. Eski local-data klasörünü yedekle. Gerçek istemci testleri gereklidir.

## v0.16 • Tek tip direksiyon sınavı

- Kurs markerı Los Santos belediye önü (`/kursgoto` yönetici). Y ile CEF, sadece $500 pratik sınav; teorik sınav yok.
- Ayrı dünyada geçici sınav aracı, sıralı 9 checkpoint, 5 dakika, 80 km/sa (2 km/sa tolerans, üç saniye aşımda başarısız), hasar sınırı 15 HP. Çıkışta/iptalde araç temizlenir; gerçek konum kayıtları korunur.
- Başarıda tek ehliyet doğrudan envantere eklenir. Kontrol, transfer ve belge gösterme sunucu tarafındadır; ehliyetsiz araç sürme teknik olarak engellenmez.
- `/sinaviptal`, `/ehliyetver ID` / `/ehliyetal ID` (yönetici) ve CEF admin işlemleri.

## v0.15 • Silah ve ruhsat

- LS Ammu-Nation dışındaki marker (`/silahgoto` yönetici), Y ile CEF ruhsat ($750), üç oyun içi silah ($3000 / $5500 / $7000) ve ortak oyun mühimmatı ($5/adet).
- Bir karakter tek seri numaralı silah taşıyabilir; ruhsat, silah ve mühimmat olmadan kuşanılamaz. Silah ve belgeler taşınamaz/verilemez, yere bırakılamaz. `/silah` veya envanterden kuşan/kaldır; ateşleme birim mühimmatı DB'de azaltır.
- Kimlik, ruhsat ve ehliyet yalnız yakındaki alıcıda açılır: `/belgegoster ID [kimlik/ruhsat/ehliyet]` veya envanter.
- Yönetici: `/silahver ID 1-3`, `/mermiver ID adet`, `/silahal ID`, `/ruhsatver ID`, `/ruhsatal ID`. Admin CEF entegrasyonu.
- Ruhsat, seri numarası, mühimmat ve ehliyet veritabanında kalır; yaralanma, araç ve oturum geçişlerinde kuşanılan oyun silahı kaldırılır.

## v0.14.3 • Sabit telefon bakma pozu

- Telefon acildiginda `CLOTHES/CLO_Pose_Watch` bir defa oynatilir ve son pozda sabit kalir; kapatildiginda animasyon temizlenir.
- `/telefonayar` bakma modunda kolun sabitlenmesi icin yaklasik 3,7 saniye bekler, sonra yerel obje duzenleyici acilir (yeni zamanlayici yok). Beklerken `/telefonayariptal` kullanilabilir; duzenleyicide ESC veya disket mevcut islevini korur.
- Telefonla konusma, yurume, kemik ve kayitli prop konum/rotasyon/olcek ayarlari degismedi. Sema 21 ve CEF kaynaklari ayni.
- Gercek istemcide son pozun ele uyumunu, kapatma/yeniden acma, duzenleme/iptal/kaydetme ve konusurken yurume davranisini test edin.

## v0.14.2 • Telefon ve icecek animasyonlari

- Onaylanan 03: `CLOTHES/CLO_Pose_Watch` sol elle telefona bakma animasyonu. Normal telefon ve `/telefonayar` ayni animasyon ve kemigi kullanir.
- Konusma pozu, sag el, yurume ve kayitli konusma ayari degismedi. Kayitli bakma degerleri silinmez; yeni sol el pozunda ekrana/ele uyumu kontrol edip gerekirse yeniden ayarla.
- Su kullanimi sonrasi `VENDING/VEND_Drink2_P` kendiliginden baslar; sol elde stok 2601 icecek kutusu gorunur ve 3,5 saniye sonra temizlenir. Ek tusa basmak gerekmez. Yiyecek ve bandaj hareketleri korunur.
- Esya kullanimi devam eden telefon gorusmesinde engellenir; esya harcanmaz. Gorusme icecek kullanirken baslarsa telefon pozu esya hareketinin bitmesini bekler.
- Esya temizligi tek zamanlayici, oturum/seri kontrolu ve sahip olunan obje slotuyla korunur. Yaralanma/araca binme/baglanti kesilmesi temizligi korunur.
- Sema 21, CEF kaynagi ve telefon modeli degismedi. Eski local-data klasorunu yedekle ve tasi; yeni pozun ve icecek kutusunun gercek istemcide gorunumu Kayra ile test edilmeli.

## v0.14.1 • Global telefon prop ayari

- Ust duzey yonetici (seviye 2): `/telefonayar`, yerel GTA dialogu ve attached-object editoru. CEF gerekmez.
- Bakma ve konusma pozlarini ayri ayri sec; disket ile pozisyon, rotasyon ve olcegi tum oyuncular icin kaydet. ESC veya `/telefonayariptal` degisikligi iptal eder.
- Reset secenekleri onay ister; bir poz veya ikisi de varsayilana donebilir. Kayit ve reset admin loguna ayni SQL transaction icinde yazilir.
- Iki global poz kaydi sunucu baslangicinda RAM'e alinir. Normal telefon kullaniminda ekstra sorgu yoktur. Mevcut telefonlar kayittan sonra yenilenir; sonraki acilislarda yeni degerler kullanilir.
- Duzenleyici yalnizca ozel model indirilmisken acilir; yedek stok model kendi donus baslangicini korur. Hareket/yaralanma/baglanti kesilmesinde duzenleme iptal edilir.
- `021_phone_prop_settings.sql` otomatik uygulanir. CEF kaynaklari ve telefon modelleri degismedi. Kayra ile iki pozun eldeki gorunumu, disket, ESC, reset, es zamanli duzenleme ve yeniden baslatma testi yapilmali.

## v0.14 • Animasyon ve etkileşim

- `/anim` veya `/animasyon`: 133 yerel animasyon kimliği, kategoriler, arama, karaktere özel favoriler.
- Yürüyüş: seçilen stil kaydedilir; yavaş yürüyüş tuşu + ileri ile uygulanır. GTA'nın normal koşusu değiştirilmez.
- Yakındaki oyuncuyla tokalaşma, sarılma ve el çakma: 2,5 metre, aynı dünya/iç mekân, 15 saniyelik karşılıklı onay. Y/N veya `/animkabul`, `/animred`.
- `/animiptal` durdurur; araç, telefon, eşya ve yaralanma geçişlerinde animasyon sahipliği bırakılır.
- Yöneticiye özel `/animtest`: yerel animasyon dizini, arama, sayfalama, en fazla 5 saniyelik önizleme.
- `020_animations.sql` otomatik uygulanır; eski local-data klasörünü yedekleyip taşı.
- Referans fikirleri: [samp-animbrowse](https://github.com/Southclaws/samp-animbrowse) (katalog ve önizleme), [n_animation](https://github.com/nickdodd25/n_animation) (yerel animasyon isimleri). Uygulama Savana için yeniden yazıldı; üçüncü taraf kodu alınmadı.
- Oyun testi: animasyonların pozları, yürüyüş ve iki oyuncudaki eşleşme gerçek 0.3DL istemcisinde doğrulanmalı.

## v0.13.3 • Telefon tutuşu ve yaralı araç senkronizasyonu

- Özgün Savana telefonunun ekran ve arka yüz yönleri düzeltildi. Onaylanan önizleme açıları modele işlendi: okuma `B0,-11,11,0,0,0,0`, görüşme `K0,3,2,10,0,0,0`. İki küçük DFF aynı TXD'yi kullanır. Ekrana bakma ve kulağa tutma pozları bağımsızdır. Görüşme sırasında yürüme korunur. Gerçek GTA kemikleri ve animasyonlarıyla görsel doğrulama gereklidir.
- Yaralı karakterde hayalet moduna ek olarak uzak araç çarpışma ayarı yalnızca yaralı istemciye gönderilir; normal sürücülerin ayarı değiştirilmez. İyileşme, bağlantının kesilmesi ve yönetim işlemleri ayarı geri alır. Bu istemci davranışı iki oyuncuyla doğrulanmalıdır; open.mp'nin uzak araç çarpışma işlevi resmi belgede dolu araçlar arası çarpışma için tanımlanır.
- Kayra ile iki yönden telefon ekranına ve görüşme tutuşuna bakın. Yaralı oyuncunun üstünden araçla geçilirken her iki ekranda da aracın hareketini, 120 saniyelik sayacı ve 20 canla iyileşmeyi kontrol edin. Logda `ghost=1 remoteOff=1` ve ardından `ghost=0 remoteOff=0` beklenir.
- Şema 19, CEF dizini, Binco ve Radmin kurulumu değişmedi. Sunucuyu kapatarak `local-data` klasörünü yedekleyin ve yeni pakete taşıyın. Radmin ayarlarını koruyun.

## v0.13.2 • Telefonla yürüyüş ve yaralı oyuncunun çarpışması

- Görüşme başlayınca iki tarafta da açık telefon ekranı kapanır. Karakter telefonunu kulağına götürürken yürüyebilir. Ekranı kulağa çevirmek için yalnızca konuşma açısı 180 derece değişti. Araca binerken telefon kaldırılır, inince devam eden görüşmede yeniden görünür.
- Yaralı karakter için open.mp hayalet modu etkinleşir. Bu sırada diğer oyuncular da bedenin içinden geçebilir. Sürücülerin veya araçların genel çarpışma ayarları değişmez. Hasar koruması, 120 saniyelik süre ve 20 canla kalkma korunur. Otomatik veya yöneticiyle iyileşmede normal çarpışma geri gelir.
- İki oyuncuyla görüşme sırasında yürüyüp dönün, telefonu her iki taraftan kapatmayı ve araçtan inmeyi deneyin. Sonra boş bir yolda yaralı oyuncunun yanından ve üzerinden düşük hızda geçin. Sürücü yaralıyı yerde görmeli, araç takılmamalı, süre baştan başlamamalı. İyileşme sonrasında logda `ghost=1` satırını `ghost=0` izlemeli. Araç fiziği ve eldeki açı 0.3.DL istemcisinde doğrulanmalı.
- Şema 19 korunur. Binco ve CEF kaynakları v0.13.1 ile aynıdır.

## v0.13.1 • Yaralanma koruması, Savana telefon ve Binco

- Yaralıyken doğrudan mermi isabeti engellenir. Yakın dövüş ve çevre hasarına karşı geçici can koruması kullanılır. HUD 1 can gösterir. İlk 120 saniyenin sonunda oyuncu 20 canla kalkar. Yönetim canlandırdığında da koruma biter.
- Özgün telefon modeli ve dokusu Windows paketinde hazırdır. Sunucuda kayıt için logda `custom prop=1`, istemci indirmeyi tamamladığında `[PHONE] player=… models ready` satırını ara. Telefon ekranını açıp bir arama yap ve kapat. Elde veya kulakta çift telefon kalmamalı.
- Yerel test varsayılanı 127.0.0.1. Radmin ile testte `config.example.json` dosyasındaki `network.bind` sunucunun 26.x.x.x adresiyse varsayılan model sunucusu aynı adrese bağlanır. Oyun UDP 7777, CEF UDP 7779 ve model indirme TCP 7777 kullanır. MariaDB yerel kalır.
- Binco karakterin başlangıç modeli ve cinsiyetini korur. Siyahi grupta 62 erkek ve 21 kadın, beyaz grupta 110 erkek ve 41 kadın modeli var. Üniformalar ve hikâye modelleri de dahildir. Skin 0 giyilebilir. 74 kullanılmaz. Gruplar oyun için elle eşleştirildi.
- Geçişten önce sunucuyu kapatıp `local-data` klasörünü yedekle. Yeni pakete aynı klasörü kopyala ve `Baslat.cmd` çalıştır. Şema 19 otomatik uygulanır. Elle güncellemede şema 18'den sonra `sql/019_binco_skin_zero.sql` çalıştır. Yeni CEF dizini `savana0131`.

## v0.13-dev • Binco ve kişisel gardırop

- Haritadaki Binco mağazasının kapısında **Y** ile gir. İçeride kıyafet simgesinde tekrar **Y** tuşuna bas. Modeli fareyle sürükleyip döndür. **ESC** ile çıktığında yalnızca onayladığın görünüm kalır.
- Katalog, karakterin kayıtlı cinsiyetine ve ilk GTA modelinin grubuna göre süzülür. Tam model değiştiği için yüz de değişebilir. Başlangıç modeli ücretsizdir. Kıyafetler $250, aksesuarlar $50–275 aralığındadır.
- Yetkili olduğun evin içinde **Y → Gardırop** ile kişisel koleksiyonunu aç. Anahtar sahibi ve kiracı kendi eşyalarını görür. Mağazada da aldığın ürünleri tekrar ücretsiz takabilirsin.
- Şapka, gözlük, maske, saat ve çanta için birer yuva vardır. Takılı aksesuarı **Konum ve boyut** ile düzenleyip kaydet. Vazgeçmek için ESC veya `/aksesuariptal` kullan.
- Yerel paketi güncellerken sunucuyu kapat ve `local-data` dizinini yedekleyip koru. Bu sürümde Binco için şema 18 eklendi. Özel veritabanlarında şema 17 üzerine `sql/018_binco.sql` çalıştırıp uygulama hesabına `character_clothing` için SELECT, INSERT, UPDATE izinleri ver.
- İki oyuncu testi için farklı başlangıç modelleriyle aynı anda mağazaya girin. İzin verilen modelleri, deneme sırasında çıkışı, tekrar satın almada bakiye değişmemesini ve yeniden girişte görünümü kontrol edin.

## Önceki sürümler ve kurulum notları

- open.mp Pawn modüler kaynak: config, database, sessions, auth, characters.
- MySQL R41-4 sürüm numaralı schema migration.
- bcrypt maliyet 12, 12–64 karakter; bekleyen whitelist ile yeni hesap kaydı.
- Asenkron işlerde oturum nesli kontrolü; giriş süresi ve deneme sınırı.
- Onaysız hesapların spawn/komut/sohbet erişimi kapalı.
- Onaylı hesap iki karakter slotuna, profil formuna ve model önizlemesine erişir. Seçilen karakter Los Santos merkezinde doğar. Rol ekonomisi ve sohbet sonraki sürümlere bırakılmıştır.
- Türkçe eski SA-MP istemci uyumluluğu için oyun mesajlarında ASCII yazım.

## Yerel kurulum (Windows)
1. Resmi open.mp Windows x86 sunucu paketini aç. R41-4 MySQL eklentisi ve
   bcrypt-samp 2.2.3 uygun Windows x86 DLL'lerini ve include dosyalarını
   kendi resmi yayınlarından kur (bunlar repoda dağıtılmıyor).
2. Ayrı bir MySQL/MariaDB geliştirme veritabanı `savana` oluştur.
   Yönetici hesabıyla `sql/001_core.sql` ve `sql/002_characters.sql` dosyalarını sırasıyla uygula.
3. Ayrı uygulama kullanıcısı oluştur ve yalnızca
   schema_migrations SELECT, accounts SELECT ve account_name/password_hash INSERT
   yetkilerini, ayrıca characters SELECT ve karakter alanlarına INSERT yetkilerini ver. Whitelist yetkisini verme. DB şifresini commit etme.
4. mysql.ini.example dosyasını mysql.ini olarak sunucu ana dizinine
   kopyala, yerel değerleri gir. config.example.json dosyasını config.json olarak
   kopyala; RCON kapalı ve sunucu duyurusu kapalı kalsın.
5. qawno include dizinine a_mysql.inc ve bcrypt.inc yerleştir.
   qawno include dizinine src/savana_*.inc modüllerini de kopyala veya compiler
   komutuna -i<proje>/src parametresi ekle. Kaynağı derle
   (gamemodes/savana.pwn). AMX'i sunucunun gamemodes
   klasörüne kopyala, sonra omp-server başlat.

Whitelist incelemesi: yönetici kullanıcı, başvuru sahibini doğruladıktan sonra
accounts.whitelist_status alanını 1 yapar. 0 beklemede, 2 reddedilmiş.
Şimdilik panel/otomatik başvuru formu yok; canlı sunucuya açmadan önce
kalıcı IP/account hız sınırı ve başvuru yönetimi eklenmeli. Bağlantı başına 3
deneme, yeniden bağlanma saldırılarını tek başına engellemez.
Test planı docs/TEST_PLAN.md. Canlı istemci ve DB bütünleşme testi gereklidir.

## Bağımlılıklar
- https://github.com/openmultiplayer/open.mp/releases
- https://github.com/pBlueG/SA-MP-MySQL/releases/tag/R41-4
- https://github.com/lassir/bcrypt-samp/releases

## v0.1 yerel testten geçiş
Sunucuyu ve MariaDB'yi tamamen kapat. Eski local-data klasörünün yedeğini al. Yeni ZIP ayrı klasöre çıkarıldıktan sonra eski local-data klasörünü eksiksiz kopyala. Baslat.cmd migration dosyalarını veri silmeden uygular. Eski hesap adın ve parolanla bağlan.

## v0.2.0 arayüz
Karakter ekranı: sol slot seçimi, orta döndürülebilir skin modeli, sağ tıklanabilir 7 profil alanı. Saç, göz ve geçmiş yeni kayıtlarda alınmaz; eski DB sütunları ve kayıtları korunur. Metin girişi yerel SA-MP diyalogları ile yapılır.
V0.2.0 geçişinde de aynı local-data yedekleme ve kopyalama yöntemi geçerli.

## v0.2.1 sinematik sahne
Her oyuncu için ayrı sanal dünyada Actor, PED duruş/konuşma animasyonları, slot başına kamera geçişi ve iki aşamalı oyuna giriş kamerası. Actor oluşturulamazsa eski model paneli yedek olarak görünür. DB şeması aynı; local-data korunur.

## v0.2.2 çift karakter sahnesi
İki ayrı Actor aynı özel iç mekânda bulunur. Boş slotta kayıtlı olmayan sahte karakter gösterilmez. Slot seçimi kamera ve bakış hedefini birlikte yumuşakça değiştirir; iki karakteri göster butonu genel kamera planına döner. Oluşturma sırasında sadece seçili slotun skin önizlemesi değişir. Oyuna girişte iç mekân sıfırlanır ve oyuncu Los Santos merkezinde doğar.

## v0.2.4 sahne görünürlüğü düzeltmesi
Tam ekran sprite kaldırıldı. Kapalı interior yerine açık kamera tarafı bulunan oyuncuya özel stüdyo nesneleri kullanılır. Alt panel 448 birimlik güvenli yükseklik içinde. /sahnetest yerel konsola Actor stream, konum ve dünya tanısı yazar.

## v0.2.5 artwork ve karakter etkileşimi
0.3.DL istemcisi gerekir (network.allow_037_clients=false). artwork.enable=true, models_path=models, ilk model kaydedildiğinde model HTTP sunucusu loopback TCP 7777 üzerinden başlar. v0.13.1 ile ilk özel telefon modeli otomatik kaydedilir. Eski hesaplar ve standart skinler korunur. Genel planda liste yoktur: karakter üstündeki tıklama bölgeleri veya isimler seçilir, kimlik alanları sonra görünür.

## v0.2.6 gece terası ve kompakt UI
Downtown Los Santos üzerinde özel açık teras, 21:00, alçak parapet, ışık ve bitkiler. Karakter adı genel planda baş hizasında kutusuz; boş yerde yalnızca tıklanabilir yeni karakter metni. Profil paneli ve kontroller küçültülüp kontroller ortalandı. DB şeması değişmedi. Gerçek istemcide ışık, şehir görünümü ve tıklama hizaları doğrulanmalıdır.

## v0.2.7 sahne yükleme ve imleç
Seyirci başlangıcı çatıya taşındı; gece 23:30, yakındaki fazla parlak ışıklar kaldırıldı. Actor stream edilmediyse otomatik kayıtlı skin önizlemesi; stream olunca önizleme kalkar. /sahnemodel istemcide görüntü yoksa elle önizleme modunu açar; /sahnetest stream tanısı yazar. ESC yalnızca karakter menüsünde imleci geri getirir; form ve oyun girişinde kapalı kalır. Fontlar küçültüldü, doğal koyu altın hover rengi. DB değişmedi.

## v0.2.8 gerçek Actor sahnesi
TextDraw model önizlemesi kaldırıldı. Whitelist doğrulandıktan sonra oyuncu özel dünyada kamera arkasına gerçek spawn edilir ve dondurulur; Actor yayınlama gerçek oyuncu konumundan yapılır. Normal oyun girişinde seçilen karakter ayrı spawn edilir. /sahneyenile gerçek Actor sahnesini yeniden kurar; /sahnetest her Actor kimliği, dünya, konum ve stream durumunu yazar. İsimler ve kompakt tuşlarda doğal küçük harf destekli ortak font, mat hover ve ESC korundu. Oyun içi HUD seçime eşlik edebilir; sahne görünümü istemcide doğrulanmalı.

## v0.2.9: canlı NPC sahnesi

Actor yerine open.mp yerleşik NPC kullanılır. Şehir terası varsayılandır; /sahnekontrol eski konuma geçer ve tekrar terası açar. Model önizlemesi yoktur. NPC havuzu 16, toplam oyuncu kapasitesi 50; NPC’ler de slot tüketir.

## v0.2.10

- Önceki kontrol terası varsayılan, gece sahnesi.
- İlk NPC sahnesi girişte 2,2 saniye ısıtılır, menü açılmadan tam yenilenir.
- Karakter formu: sol panel kaldırıldı, sağ alanlar küçüldü, kontroller ortalandı.
- Her alan ayrı dialog ID; kapanış ve kısa gecikme ile açılış.

## v0.2.11

Kesintisiz başlangıç: sahne yenilemesi opak yükleme maskesi altında, kamera ve NPC’ler menüye geçerken korunur. İsimler yalnızca bilgi kartında; karakter gövdesine tıklanır. Native SA-MP imleci. Yerel IC/OOC RP sohbeti, /me /do /b /s /w, /rpkomutlar. Mesafe, interior ve sanal dünya kontrolleri; 850 ms mesaj bekleme süresi ve 100 karakter sınırı.

## v0.2.12

/do açık yeşil (#92D39A); /me mor (#C3A2E8). Karakter seçiminde ve oluşturma ekranında kamera oklarının yönü düzeltildi.

## v0.3.0 — Envanter

Kompakt boş karakter kartı. /envanter veya /i ile 5 tür eşya, toplam 10 kg sınır, SQL tabanlı karakter başına kalıcılık. Su ve sandviç RP tüketimi (ihtiyaç sistemi henüz yok), bandaj +20 can (en fazla 100), kimlik görüntüleme, telefon altyapısı. Atma kalıcı silme; yere bırakma/takas henüz yok. Başlangıç paketi yalnızca bir kez.

## v0.4.0 — Banka ve ATM

Karakter başına SQL cüzdanı, başlangıç $250 nakit ve $1000 banka; /para oyun içi nakit, /atm veya /banka fiziksel ATM yakınında yatırma/çekme. Dünya, interior, mesafe, yaya ve tutar kontrolleri; atomik iki bakiye değişimi ve SQL audit trigger. Pershing Square test ATM konumu görsel test gerektirir.

CEF ENVANTER v0.4.7
0.3.DL-R1 istemcisi icin resmi omp-cef v1.4.2 client-files arsivini kullanin: https://github.com/aurora-mp/omp-cef/releases/tag/v1.4.2
Oyunu kapatin, GTA klasorunu yedekleyin; cef.asi ve cef klasorunu ASI loader bulunan GTA klasorune yerlestirin. /cefkontrol ve /i ile test edin. CEF zorunludur. Yerel slot siralamasi istemcide tutulur; miktarlar SQL tarafinda saklanir. Yere birakma, yerden alma ve yakin oyuncuya verme CEF uzerinden yapilir. Telefon ve kimlik devredilemez.

v0.4.4: /i CEF envanter; /atm ve /banka Pershing Square ATM yaninda CEF. Esya islemleri 3 metre, ayni interior ve sanal dunya. Yerdeki esyalar SQL de saklanir ve yakin panelinde listelenir, fiziksel 3B obje yoktur. Verme ve alma miktarlari sunucuda dogrulanir. Eski TextDraw envanteri kaldirildi. Mevcut local-data klasorunu yedekleyip koruyun; schema 5 eklemelidir.

V0.4.5 - CEF STABILITY
- Sunucu ve istemci birlikte omp-cef v1.4.2 olmalidir. Eski istemci ile karistirmayin.
- Resmi istemci: https://github.com/aurora-mp/omp-cef/releases/download/v1.4.2/client-files-v1.4.2.zip
- GTA'yi kapatin. Eski cef.asi ve cef klasorunu GTA disinda yedekleyin;
  yeni paketi GTA kokune yerlestirin. ASI loader ve normal oyun dosyalarini
  koruyun. GTA'nin baska konumlarinda ikinci aktif CEF kopyasi kalmamali.
- Sunucu ve MariaDB kapaliyken eski local-data klasorunun bir yedegini alin;
  yeni surumun kokune kopyalayin. SQL semasi degismedi. Baslat.cmd ile acin.
- Giriste /cefkontrol: init=1 reason=0 ready=1 beklenir. /i sonrasi
  sent=1 created=1 page=1 fail=0 beklenir. ESC/Kapat, tekrar acma ve ATM'yi deneyin.
- reason=2 istemci/sunucu surum uyumsuzlugu, fail=1 CEF hazir degil,
  fail=2 tarayici olusturma reddi, fail=3 tarayici yaniti yok, fail=4 UI yaniti yok.
- CEF basarisizsa eski envanter acilmaz. client.log ve sunucu [SAVANA][CEF]
  loglarini inceleyin. Temiz 0.3.DL-R1 kurulumunda yalniz gerekli CEF/ASI loader
  ile test etmek, grafik modlariyla olasi cakismalari ayirmaya yardimci olur.

V0.4.6 - Native Chromium context menusu kapatildi. Dolu esya slotu ve yerdeki esya Savana islem menusunu korur; bos alan ve ATM sag tikta tarayici menusu gostermez. CEF v1.4.2 istemcisi degismez; ayni kurulumla kullanin.

V0.4.7 - Fiziksel yer esyalari: SQL kayitlari oyuncu yaklastiginda yeniden goruntulenir (35 metre, oyuncu basina en yakin 32 obje). Yerdeki listede 3 metre icindeki en yakin 12 kayit gorunur. Su, sandvic ve bandaj yere birakilabilir; diger tum esyalar (telefon, kimlik ve gelecekteki silah, uyusturucu, arac anahtari dahil) varsayilan olarak birakilamaz veya devredilemez. Mevcut GTA modelleri kullanilir: sise, yiyecek ve medikal canta. Model yuksekligi oyun icinde test gerektirir. Son adet alininca obje kaldirilir. CEF v1.4.2 ve SQL sema 5 degismedi.

V0.4.8 - Yer modeli Z ofseti duzeltildi: sise 1.05 m, yiyecek/medikal canta 1.10 m. Sadece model konumu degisir; eski yerdeki esyalar da ayni duzeltmeyle gosterilir. Eğimli zeminlerde kesin temas henuz garanti edilmez. CEF istemcisi ve SQL semasi degismedi.

## v0.5.0 — HUD ve ihtiyaçlar

- Ayrı, odak almayan CEF HUD: karakter adı, ID, sunucu saati, can, zırh, açlık ve susuzluk. GTA para, silah, radar göstergeleri korunur. /hud yerel HUD'a geri dönüş ve yeniden deneme sağlar. Envanter/ATM açıkken özel HUD gizlenir.
- Açlık her 180 aktif oyun saniyesinde, susuzluk her 120 saniyede 1 puan azalır. Başlangıç 100. Yemek +25, su +30 (100 tavan); bandaj +20 can. Tam dolu ihtiyaç tüketilemez. Sıfırda dakikada 2 can kaybı, minimum 1 can. Çevrimdışı azalma yok.
- Schema 6 yeni character_needs tablosunu ekler; 30 saniyelik kayıt, çıkışta kayıt, tüketimin envanterle tek SQL işlemi olması. Ani süreç kaybında son periyodik kayıttan sonraki süre kaybolabilir.
- Tüketim ve yerden alma/bırakma sonrasında CEF kapanır, kısa ped animasyonu ve elde eşya modeli gösterilir. Animasyon, model hizası ve HUD gerçek istemcide test edilmelidir.
- Payday henüz etkin değil; HUD üzerinde gösterilmez. Mevcut CEF v1.4.2 istemcisini değiştirmek gerekmez.

## v0.5.1 — HUD imleç düzeltmesi

HUD tarayıcısı odak ve sohbet kontrolü olmadan oluşturulur; envanter ve ATM etkileşimleri değişmez. Veritabanı şeması ve CEF istemci sürümü aynı kalır.

## v0.5.2 — HUD ve zemin görünümü

HUD 288×102 CSS piksele büyütüldü; yazılar ve ikonlar orantılı büyüdü, odak kapalı kaldı. Su, yiyecek ve bandajın dünya modelleri önceki sürüme göre 0,30 m yukarı taşındı. SQL koordinatları, eşya miktarı, pickup mesafesi ve yetkileri değişmedi. Mevcut yerdeki eşyalar da yeniden projelendirilir. Eğimli zeminde kesin temas henüz garanti edilmez; istemcide test edilmeli. CEF kaynak adı savana052, istemci v1.4.2 değişmedi.

## v0.5.3 — İhtiyaç ve animasyon ayarları

HUD değişmedi. Açlık/susuzluk sıfır olduğunda can kaybı artık yok. Su sol ele takılır; hamburger değişmedi. Bandaj için üç saniyelik el hareketi ve küçültülmüş medikal çanta kullanılır (yerleşik animasyonla yaklaşık sargı görünümü). Dünya modeli önceki sürüme göre su 0,15 m, yemek 0,15 m, bandaj 0,18 m aşağı alınır. Kalıcı koordinatlar ve SQL şeması değişmez. Zemin teması ve animasyonlar canlı oyunda doğrulanmalıdır.

## v0.5.4 — Otomatik emote ve zemin performansı

Başarılı tüketim, yere bırakma ve toplama işlemleri 20 m yerel mor /me mesajı üretir; başarısız işlemler emote üretmez. 2 m hareket eşiği ve 2 s normal sorgu aralığı, hareketsizken 10–11,5 s kontrol, işlem bildiriminde yaklaşık 0,5–1 s içinde birleştirilmiş yenileme (bekleyen SQL varsa sonucu bekler). Oyuncu başına 2 s yer işlemi deneme aralığı; 3 m içinde 12 mevcut yığın varsa yeni bırakma reddedilir. Eşyalar silinmez. 60 s sunucu logu sorgu/bildirim sayısını verir. Simülasyon gerçek çok oyunculu yük testi değildir.

## v0.6.0 — Yer sistemi beklemede

Yere bırakma/alma UI ve sunucu kodundan çıkarıldı; yer modülü derlemeye dahil edilmez, zamanlayıcı ve envanter zemin sorguları yok. Eski SQL kayıtları silinmez, oyun içinde görüntülenmez. Kullanma ve oyuncuya verme korunur. Su native SPECIAL_ACTION_DRINK_SPRUNK ile 4,5 s; native kutu dışında ek model yok. Bandaj hareketi korunur, elde çanta yok. HUD/animasyon istemci testi gerekir.


## v0.6.0 — Market
- Pershing Square (spawn/ATM yakını) ve Idlewood: /market, /gir, /cik.
- CEF: kategori, ürün görseli, stok, sepet, adet, nakit/banka kartı. Su $2, hamburger $8, bandaj $5 (başlangıç fiyatları).
- SQL 007 otomatik; stok, işletme kasası, cüzdan, envanter tek işlem. /isletme, /isletmeal ($10.000 banka), /isletmekasa (kasa -> banka), /isletmestok ($90 kasa, her üründen +10).
- /me ve /do UTF-8 Türkçe harfleri native SA-MP sohbeti için CP1254'e dönüştürür; istemcinin Türkçe kod sayfası gerekir. Yere item bırakma kapalı.
- Kurulumda eski local-data klasörünü koruyun; sunucuyu durdurup yeni paketi kopyalayın.

## v0.6.1 — Devlet marketleri, konum ve emote
- 13 orijinal 24/7 kapısı + Pershing Square: sarı bilgi markerına yaklaş, Y ile içeri gir ve market UI açılır. ESC ile alışverişi kapat, giriş noktasında Y ile çık. İç mekânda kapıdan uzakta Y alışverişi tekrar açar.
- Devlet işletmeleri satılık değildir; eski sahiplik kaldırılır, kasalar/ürün stokları korunur. Stok her 15 dakikada en az 100 adede tamamlanır.
- Son konum, açı, interior ve world: karakter başına 60 saniyede bir ve çıkışta son geçerli örnek kaydedilir; ölümde başlangıç noktasına dönülür.
- /me /do Türkçe emote: CEF HUD'da Unicode, eski sohbet ise CEF yoksa yedek. Normal GTA chat klavye/kod sayfası giriş kısıtları devam eder.
- CEF metin seçme/kopyalama kapalı; envanter sürükleme ve sayı girişi korunur.
- Migration 008 otomatik. Kapı koordinatları: CIT Tools 24-7 interior 4, 6, 18 listeleri. İç mekân 17 ortak şablon, her market ayrı world.

## v0.7.0 — Savana Motors
- Rodeo'da galeri markerı (Y, /galeri yakınlık şartı). Haritada galeri ve benzin ikonları. Canlı oyun aracı önizlemesi, 6 araç/6 renk, nakit veya banka, 60 saniyelik özel dünyada test sürüşü.
- Bravura $900; Sentinel $4500; Premier $6500; Rancher $11000; Sultan $18500; Elegy $22000. Bravura başlangıç test aracıdır.
- Karakter başına 5, sunucu başına 300 kalıcı araç. SV + DB ID plaka, kalıcı sahibi ve devredilebilir anahtar yetkisi. /arac veya Y, /araclarim, /anahtarver ID, /anahtaral ID.
- Motor, kilit, far, bagaj, park; yakıt ve km, sağlık ve fiziksel hasar. 60 saniyede bir ve araçtan çıkış/bağlantı kesilmesinde kaydetme; hasarlı araç düşük sağlıkla yeniden doğar.
- Idlewood benzin/servis markerı: %1 yakıt $1 nakit, onarım $100. Bagaj 50 kg, su/hamburger/bandaj transferi; önemli itemler korunur.
- Migration 009 otomatik; local-data korunmalıdır. Fiziksel galeri/teslimat/benzin koordinatları ve canlı kamera istemci testinde kontrol edilmelidir.

## v0.7.1 — Hesap tabanlı yönetim
- Yerel test sunucusunda Baslat.cmd çalışırken Admin_Yonet.cmd dosyasını açın.
  Whitelist onaylı giriş hesabını seçin; 2 yönetici, 1 moderatör, 0 yetki kaldırma.
  Onaydan sonra aktif karakterde /admin yazın. Yeniden bağlanma gerekmez.
- Yönetici: /paraver ID miktar, /bankaver ID miktar, /itemver ID su/hamburger/bandaj adet,
  /canver ID 1-100, /zirhver ID 0-100. Nakit ve banka ayrı ayrı en fazla 1.000.000.
- Her iki seviye: /galerigoto, /gotopos X Y Z, /goto ID, /gethere ID, /kick ID.
- Menüleri kapatın; teleport için yürüyerek olun. Para ve eşya kalıcıdır,
  kapasite ve bakiye sınırları geçilemez; yönetim işlemleri admin_actions tablosuna kaydedilir.
  Can ve zırh sadece canlı test değeridir. Normal oyuncular yetki alamaz.
- 010 numaralı eklemeli migration önceki hesapları, araçları ve konumları korur.
  Güncellemede local-data klasörünün tamamını saklayın.

## v0.7.2 — Galeri önizlemesi
Sağ detay paneli sıkıştırıldı ve kaydırma çubuğu kaldırıldı. Açık hava önizlemesi
oyuncuya özel sanal dünyada, öğlen ışığında başlar. Sol fare tuşuyla canlı araç
alanını sürükleyerek kamerayı aracın etrafında 360° dolaştırın. Araç modeli ve
renk seçimlerinde kamera açısı korunur. Menü kapanınca gerçek galeri konumuna
ve önceki oyun saatine dönülür; satın alma ve test sürüşü konumları değişmez.
Yeni CEF kaynağı savana072 otomatik dağıtılır; eski local-data korunmalıdır.

## v0.8.0 — Stabilizasyon
- GTA varsayılan sarı interior giriş/çıkışları open.mp ayarı ve başlangıç çağrısıyla kapalı. Savana'nın Y ile marketleri ve diğer özel geçişleri açık.
- Galeri ve test sürüşü kapanışı, ölüm/bağlantı kesilmesi ve başarısız timer/araç girişleri temizlenir. Özel dünyalar son konum olarak kaydedilmez; özel market geçişi önbelleğe hemen işlenir.
- Checkpoint başlangıç durumu, boş karakter textdraw metni ve geçersiz textdraw kontrolü, animasyon temizliği.
- CEF zamanlayıcı oluşturulamazsa menü kapanır ve normal oyun geri gelir; kapatma sırasında oturum ve arayüzler temizlenir.
- pawn-lang/sa-mp-fixes listesinde yer alan ilgili düzeltme kategorileri incelenerek yerel open.mp uyumlu korumalar uygulanmıştır; tüm eski SA-MP include'u eklenmemiştir. İstemci motoru hatalarının tamamını gamemode düzeltemez.
- Meslek sistemi ertelendi. Şema 10 ve CEF kaynağı savana072 değişmedi; mevcut veriler korunur.

## v0.12.3 — Kompakt telefon ve mesaj alıcısı
Telefon ekranı kısaltıldı, mesaj alıcısı numara ya da rehber adıyla seçilebilir. Aynı isim birden çok numaraya aitse kişi seçimi gerekir. Sunucu önceden kayıtlı numarayı doğrular.

v0.13.1 ile telefon pakete dahil edildi. Model eksikse 18868 ve standart görüşme animasyonu devreye girer.


### v0.46 test notes
- `/mcikis` and `/bcikis` are admin-only. Stand inside the respective public shop facing into the interior; save the shared door pose, and entry remains 1.3 m forward. Individual storefront virtual worlds are unchanged.
- The migration `043_phone_shop_exits.sql` adds shop exit overrides and a bounded, explicitly chosen JPEG thumbnail for the shared phone/Twitter profile. Camera captures remain local unless the user deliberately selects one as a profile picture. No full-resolution photo upload is performed.
- Camera opens directly in selfie mode: left click takes one game frame, right click switches cameras, the wheel moves camera distance, ESC closes and restores native HUD. Current CEF v1.4.2 can toggle native HUD components, not the displayed native chat history; use normal client chat visibility controls if necessary. Older clients have the existing manual capture fallback.
- Native garage entry cannot be removed through the exposed open.mp/CEF server APIs. The static doors remain, with earlier entrance guard and under-floor recovery. Validate all relevant doors in the actual client.
- Nearby handset tones are synthesized by the CEF HUD, with a distance-based volume and native short positional sound fallback when HUD is unavailable. Test actual audio on the installed CEF client.

### v0.47 performance and phone test notes
- One prewarmed, empty CEF browser per character: a closed page is unloaded into an idle document, then the browser is reused only after an idle-ready acknowledgement. A cold create remains the fallback. No inactive app scripts or per-app background browser pool. Log records page readiness and initial snapshot times in milliseconds.
- Device-local Low/Normal/High quality controls shared CEF effects; phone motion uses transforms, and garage checks skip far-away door candidates. Stationary vehicle HUD reuses its zone label.
- Camera: hold WASD to adjust orbit/height, mouse wheel to zoom distance, right click switches modes, left click captures. Existing native SA-MP chat cannot be hidden via the pinned CEF API; press F7 before entering camera if needed. Camera controls are hidden during capture.
- Gallery import removed; local photos stay intact. Twitter profile edit icon opens the existing photo settings. Settings account arrow/subpage removed and wallpaper controls stay inline.
- Migration 044 removes only the manual public shop exit overrides, restoring fixed approved door poses and preserving shop virtual worlds. Back up your database before upgrading.
