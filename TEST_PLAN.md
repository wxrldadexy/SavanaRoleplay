# v0.2.8 kabul kriterleri (istemci testi gerekir)
- Boş DB / yanlış migration / DB bağlantısının olmaması girişe izin vermemeli.
- Benzersiz hesap kaydı bcrypt hash saklamalı, whitelist 0 olmalı.
- İki aynı isim kaydı tek hesap oluşturmalı (büyük/küçük harf dahil).
- 3 geçersiz giriş denemesi oturumu kapatmalı.
- Geçersiz parola, onaysız veya reddedilmiş whitelist oyuncuyu oyuna almamalı.
- Onaylı hesap doğru parolayla karakter menüsüne girmeli; seçmeden spawn olmamalı.
- Bağlantı kopup aynı slot yeniden kullanıldığında eski SQL/bcrypt callback'i etkisiz kalmalı.
- Kayıt/giriş ekranından spawn, komut, chat kullanılamamalı.
- 60 saniyelik auth timeout çalışmalı.
- DB servis kesintisi, çift callback ve yeniden bağlanma senaryoları denenmeli.
- Parolalar loglarda veya repo dosyalarında yer almamalı.

## Karakterler
- v0.1 hesabını ve whitelist onayını koru.
- İki slot, geçerli profil, doğum tarihi, skin ve yeniden bağlanmada kalıcılık.
- Aynı ismi/slotu iki kez kaydetme; boş veya geçersiz alanları reddet.
- İptal ve ESC sonrası /karakter ile menüye dön.
- Başka bir hesaba ait karakter seçiminde sahiplik kontrolü.
- Oyuncu bağlantısı kesilirse eski SQL callback işlem yapmamalı.
- Karakter seçilmeden oyun dünyasına girilmemeli.

- Yeni UI: slot seçimi, mevcut profil görüntüleme, düzenlenebilir 7 alan, eksik form kaydedilememesi, skin döndürme ve seçim, iptal sonrası menüye dönüş.
- Saç, göz ve geçmiş alanları sorulmamalı; önceki kayıtlar korunmalı.

- Sinematik sahne: Actor görünürlüğü, idle animasyonu, skin değişimi, kamera okları, slot değişimi, oyuna giriş ve bağlantı kesilince Actor/Timer temizliği. İki oyuncu birbirlerinin sahne Actor nesnesini görmemeli.

- İki kayıtlı karakter aynı anda aynı özel odada görünür; birine tıklandığında diğeri silinmez. Karakterlere dön butonu genel plana döner. Boş slot, skin taslağı, vazgeçme ve tekrar bağlanma denenir.
- Oyuna giriş sonrası interior 0 ve virtual world 0, LS spawn ve oyuncu kontrolü doğrulanır.

- 0.3.DL istemcisi bağlanır, 0.3.7 reddedilir; model HTTP portu ilk özel model kaydedildiğinde yalnızca loopback adresini dinlemeli. Henüz özel model yok, HTTP indirme testi ileride yapılacak.
- Genel planda liste ve profil paneli yok; iki karakterin adı ve gövdesi ayrı seçilebilir. Tıklama bölgeleri farklı çözünürlük ve en-boy oranlarında doğrulanır.

- v0.2.8: Downtown terasında saat 21:00, şehir silueti, çatı görünürlüğü ve zemin/Actor hizası. Genel planda isimler baş hizasında ve kutusuz; boş konumda yeni karakter metni; profil kartı ve ortalanmış kompakt kontroller. Kamera yakın plan, dönüş, ESC ve oyun içine geçişte saat 12:00.

- v0.2.8: ESC menu ve preview ekranlarında imleci geri getirir; diyalogda ve oyun girişinde geri getirmemeli. Hover beyaz değil koyu altın, küçültülmüş isim ve buton fontu. Actor yayınlanamazsa kayıtlı skin önizlemesi görünür, stream geldiğinde kalkar. /sahnemodel ile yerel görüntü tanısı. Gece 23:30 ve skyline; /sahnetest loglarını kontrol et.

- v0.2.8: whitelist onaysız kullanıcı özel sahneye spawn edilmemeli; onaylı kullanıcı donmuş halde özel dünyada kamera arkasında spawn olur. Actor gerçek model olarak görünür; önizleme yok. /sahneyenile gerçek Actor sahnesini yeniden kurar. Menüden seçilen skin ile gerçek oyun spawnı yapılır, kontrol açılır ve özel sahne silinir.

- v0.2.9: Sunucu açılışında NPC ready=1, gerçek NPC görünürlüğü 0.3.DL istemcisinde; /sahnekontrol ile eski konum ve teras karşılaştırılır. Çıkışta NPC silinir; whitelist ve kayıtlı karakter korunur.

- v0.2.10: ilk girişte komut olmadan karakter görünmeli; 500 yükseklikte eski kontrol terası varsayılan. Karakter formu tüm yedi alan, kamera ve skin düğmeleri, boşluklar ve ESC. Ad girip doğum tarihi aç; önceki alanın metni taşınmamalı. Kaydet ve yeniden bağlan.

- v0.2.11: girişten menüye NPC kaybolması olmamalı; yükleme maskesi menüden önce kalkmalı, isim olmadan her karakter ve boş slot tıklanabilir, ESC native imleci geri getirir.
- RP sohbet: iki onaylı aktif karakterle aynı dünya/interior ve 5/20/40m eşiklerinde IC ve komutları dene; uzak, farklı world/interior, login veya NPC alıcı mesajı almamalı. Boş, uzun ve hızlı mesajların reddini kontrol et.

- v0.2.12: /do yeşil ve /me mor görünmeli. Karakter seçiminde ve oluşturma ekranında sol/sağ okların kamera dönüş yönünü istemcide doğrula.

- v0.3.0: boş karakter kartı kompakt; /envanter ve /i yaya iken, kullan/at/ESC, sıfır yığın, yeniden bağlanınca kalıcılık, farklı karakterin ayrı envanteri; telefonda ve kimlikte atma yok. MariaDB smoke: başlangıç, atomik azaltma, sıfırda tekrar başlangıç yapılmaması.

- v0.4.0: /para, ATM objesi ve etiketi; 3m mesafe, dünya/interior, araçta ret, envanterle çakışmama, yatırma/çekme, sıfır/negatif/çok büyük tutar ve yetersiz bakiye ret; HUD ve SQL kalıcılığı yeniden girişte. SQL smoke: toplam korunur, stale write reddi, audit iki satır.

## v0.4.5 CEF client acceptance (manual, Windows)
- Match server component and client files to upstream v1.4.2; test both clean 0.3.DL-R1 and the existing modded client.
- Before opening a UI, /cefkontrol should show init=1 reason=0 ready=1. After /i, sent=1 created=1 page=1 fail=0.
- Open /i, drag slots, use item, cancel/close with ESC and close button, reopen. Test pause menu mouse after close.
- Test ATM cash/bank operations near Pershing Square, ESC close and re-open. Verify unchanged SQL balances and inventory after reconnect.
- Missing/old CEF client: clear init reason or timeout, no browser request until ready, no classic fallback.
- CI compiles Pawn and boots open.mp + DB; it cannot verify rendering or Direct3D on a GTA client.

## v0.4.6 context menu hotfix
- Right-click occupied inventory and ground items: only the Savana menu opens.
- Right-click empty slots, blank overlay, ATM and busy/loading screens: no Chromium menu or white overlay.
- Close and reopen with ESC; verify drag/drop and ATM still work.

## v0.4.7 physical ground acceptance (manual Windows client)
- Drop water, food and bandage; visible object near feet after refresh; close/reopen inventory and pick partial quantity then final quantity. Confirm last object disappears.
- Test two players in same position/world/interior; another world/interior does not see or pick the item. Leave range, return; restart the server with DB preserved, approach saved row.
- Phone/ID cannot be dropped or given. Future catalog entries default deny. Check UI and SQL guards.
- Check model offsets on street, pavement, stairs; current model height is approximate and not terrain raycast.

## v0.4.8 ground-height calibration
- Recheck all three props on flat pavement, then on steps/slopes. The offset is calibrated by model, not a terrain raycast.
- Old ground rows should display lower after server restart with preserved DB. Pickup distance and inventory quantities must remain unchanged.

## v0.5.0 istemci kontrolü
- v0.4.8 local-data yedeğiyle güncelle; hesap, karakter, para, envanter ve yerdeki eşyalar korunmalı.
- Giriş/karakter seçimi sırasında yeni HUD yok; normal spawn sonrası sağ altta kompakt HUD. Nakit, radar ve silah orijinal GTA HUD'unda; çift can/zırh göstergesi yok.
- /hud iki kez: orijinal can/zırh geri gelmeli, sonra CEF HUD yeniden açılmalı.
- /i, /atm, ESC ve sağ tık: imleç/focus düzgün, HUD geri gelmeli.
- 120/180 saniye bekle; susuzluk/açlık birer puan düşmeli. Su/yemek kullan; miktar bir azalır, ihtiyaç artar, model/animasyon görünür. Tam doluyken tüketim reddedilir.
- Yerde eşya bırak/al; doğru model, diz çökme hareketi, miktar ve SQL doğruluğu. Animasyon bitince elde model kalmamalı.
- Çıkış/restart/giriş: ihtiyaç kaydı korunmalı; çevrimdışı zaman azalmamalı.
- İki karakterin ihtiyaçları ayrı olmalı; düşük değer uyarıları, sıfırda can kaybı olmaması ve bandaj can artışı doğrulanmalı.

## v0.5.2 görsel kontrol
- HUD 288×102, yazılar/ikonlar daha büyük; imleç almamalı.
- Önceki sürümde yerde bırakılmış ve yeni bırakılan su, yiyecek, bandaj düz zeminde görünmeli; eğimli zeminde de kontrol edilmeli. Yerden alma mesafesi ve miktarlar aynı kalmalı.

## v0.5.3 istemci kontrolü
- Açlık/susuzluk sıfırda en az 2 dakika bekle; diğer hasar yokken can aynı kalmalı.
- Su sol elde ve ağız hizasında, hamburger öncekiyle aynı, bandaj el hareketi ve küçük çanta. Animasyon bitince model silinmeli.
- Düz zeminde su, hamburger ve bandajı bırak; eski SQL satırları da yeni yükseklikle görünür. Eşya toplanabilir olmalı; eğimli zeminde tekrar dene.

## v0.5.4 istemci ve yük kontrolü
- Su/yemek/bandaj ve yerdeki her eşya için yerel /me, yalnızca başarıdan sonra; miktar, mesafe ve dünya doğru. Başarısız işlem emote üretmez.
- İki istemci aynı konumda: bırak/topla, bekleyen sorgu sırasında silinen eşya geri gelmemeli; farklı dünya/interior görünmemeli.
- 2 saniye içinde ardışık yer işlemi reddedilir; 3 m içinde 12 yığın dolunca yeni bırakma reddedilir ve envanter korunur.
- 60 s boyunca hareketsizken [SAVANA][GROUND] logunu gözle, sonra hareket ve bırakma/toplama yap. Sorgu sayısı dururken azalmalı; istemci FPS ve sunucu gecikmesini ayrıca ölç.

## v0.6.0
- Envanterde yer bölümü ve bırak/al düğmeleri yok; eski yerdeki eşyalar görünmez. Konsolda GROUND disabled=1.
- Su kullan: native Sprunk kutusu, 4,5 saniye sonra aksiyon temizlenir. Bandaj elde model yok; hamburger aynı. Kullanım emote ve SQL miktarı doğru olmalı.
- Oyuncuya verme, ESC, slot sürükleme, ATM ve HUD geçmiş davranışı korunmalı.


## v0.6.0 market
1. Pershing Square ATM yaninda /market; uzakta reddedilmeli. /gir ve /cik ile interior/world kontrolu.
2. Sepete su, hamburger, bandaj ekle; adet ve toplam; nakit ve banka karti ile ayri ayri al.
3. Envanter artisi, cüzdan azalisi, isletme kasasi artisi ve stok azalisi ayni tutarda; yeniden baglan.
4. Yetersiz bakiye/agirlik/stok durumunda hicbir degisiklik olmamali. ESC, sag tik ve HUD imlecini kontrol et.
5. /isletme ve sahiplik: banka bakiyesi yetersizken reddet; sahibi olunmayan kasadan para/stok islemi reddet.
6. /me ve /do: ç ğ ı İ ö ş ü Ç Ğ Ö Ş Ü; oyun istemcisinin Turkce kod sayfasini kontrol et.

## v0.6.1
1. Pershing Square markerına gidip Y; CEF açılır, ESC ve Y ile çık. Komutla giriş ve işletme satın alma yok.
2. Idlewood/Commerce/Mulholland ve diğer 24/7 markerlarını kontrol et. Market ayrı world olmalı.
3. Sokakta hareket et, 2 saniye bekle, çıkıp yeniden bağlan. Konum ve yön aynı. Markette çıkıp yeniden girişte aynı interior/world. Ölümde başlangıç noktası.
4. /me ve /do için Türkçe harfler: CEF HUD üstünde mor/yeşil emote; HUD kapalıyken legacy sohbet.
5. CEF metin seçme/kopyalama engeli, envanter drag/drop, banka sayı girişi ve ESC test.

## v0.7.0
1. Rodeo galeri harita ikonuna git, markerda Y. Altı model ve renk, canlı araç ve ESC kamera/dünya dönüşü.
2. 60 saniyelik test sürüşü; erken inme, ölüm ve bağlantı kesilmesi. Test aracı kalıcı değil.
3. Bravura $900; nakit/banka ayrı ödeme, yetersiz bakiye ve limit. Araç teslimat alanında plaka/anahtar.
4. Y veya /arac ile motor, kilit, far, park, bagaj ve yakıt. Anahtarsız oyuncunun sürücü olamaması.
5. Yakındaki oyuncuya /anahtarver ID; /anahtaral ID ile geri al. Ayrı karakterler ve yeniden bağlantı.
6. Bagaja su/kullanılabilir eşya koy/al; karşılıklı miktar, kapasite, önemli itemler korunur.
7. Sürüşte km/yakıt, park ve yeniden başlatmada araç konumu, hasar, renk, kilit ve plaka. Idlewood servis noktasında nakit yakıt/onarım.

## v0.7.1
1. v0.7.0 local-data klasörüyle açın; sunucuda ADMIN ready=1 ve DB ready=1 görünmeli.
2. Henüz yetkisiz oyuncu /admin, /paraver 0 100, /galerigoto yazınca reddedilmeli.
3. Admin_Yonet.cmd ile onaylı giriş hesabını 2 yapın. Aktif karakterde /admin; tekrar giriş gerekmez.
4. Menüleri kapatıp /paraver 0 100000, /bankaver 0 50000, /itemver 0 su 5;
   HUD, ATM, envanter ve yeniden girişte bakiye/eşyayı kontrol edin (ID'yi gerçek ID ile değiştirin).
5. /galerigoto ile galeriye ışınlanın, Y ile açın. /gotopos, /goto, /gethere komutlarını uygun oyuncularla sınayın.
6. /canver 0 50, /zirhver 0 25; sıfır ve sınır dışı girişleri, negatif tutarı, dolu envanteri deneyin.
7. Seviyeyi 1 yapınca para/eşya/can/zırh reddedilmeli, teleport çalışmalı. Seviyeyi 0 yapınca tüm yetkililer reddedilmeli.
8. İkinci oyuncuda /kick ve eşit/yüksek yetkiliye müdahale korumasını kontrol edin.
9. SQL smoke varsayılan yetkisizlik, rol verme/kaldırma, kayıt ve geri alma davranışını doğrular;
   gerçek oyunculu komutlar manuel test gerektirir.

## v0.7.2
- Galeriyi Y ile aç; sağ panelde tüm butonlar görünmeli, kaydırma çubuğu olmamalı.
- Araç dış mekanda, gündüz ışığında ve ön çapraz açıdan görünmeli.
- Sol fareyle önizleme sahnesini iki yöne sürükle, bir tam tur tamamla.
- Fareyi alan dışına taşıyıp bırak; sürükleme bitmeli. Sağ tık, menü düğmeleri ve ESC çalışmalı.
- Renk/model değiştir; kamera açısı korunmalı. Tekrar açınca başlangıç açısı kullanılmalı.
- Satın alma, test sürüşü, ESC ve bağlantı kesilmesinde önizleme silinmeli;
  teslim konumu ve oyuncunun eski saati korunmalı. CEF kaynak sürümü savana072.
- 1080p ve 720p istemcide bildirim, renkler, satın alma ve test sürüşü butonlarını kontrol et.

## v0.8.0
1. Sunucu konsolu: Vanilla interior markers disabled=1 ve DB ready=1.
2. GTA'nın orijinal sarı girişleri görünmemeli ve otomatik geçiş olmamalı. Savana marketinin Y ile girişi/çıkışı, ATM ve galeri çalışmalı.
3. Marketten hemen çıkış sonrası bağlantıyı kapatıp açın; doğru dış mekan. Markete giriş sonrası tekrar bağlantı; doğru özel market.
4. Galeride kapat/ESC; kamera, hava, kontrol, gerçek konum geri gelmeli. Galeri açıkken bağlantıyı kesip tekrar girin; önizleme sahnesine doğmamalı.
5. Test sürüşünü süre, araçtan inme, araç hasarı/ölüm, bağlantı kesme ile bitirin. Geçici araç ve zamanlayıcı kalmamalı.
6. Yiyecek/içecek animasyonu sırasında ölüm ve yeniden doğuş; aksesuar/animasyon takılmamalı.
7. Karakter seçimi, HUD, envanter, ATM, araç satın alım ve yönetim önceki sürüm gibi çalışmalı.
8. İki oyuncuyla karakter seçimi, market ve test sürüşü dünyalarının birbirine karışmadığını kontrol edin.
9. Meslek paneli yoktur; önceki kararla ertelenmiştir.
