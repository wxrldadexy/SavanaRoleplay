# Savana v0.9 geliştirme test planı

Bu sürümde mevcut iki admin seviyesi ve operatör tarafından yetki verme korunur. /admin CEF oyuncu ve mülk işlemleri; /ahelp yazılı komut listesi. Meslek sistemi ertelenmiştir.

## Kurulum
- Sunucuyu durdurun; mevcut local-data klasörünü yedekleyin.
- Windows test paketini ayrı klasöre çıkartın. Eski local-data klasörünü bu klasöre kopyalayın, aynı anda ikinci sunucu çalıştırmayın.
- Baslat.cmd otomatik eklemeli 011–013 migration uygular. Admin_Yonet.cmd üzerinden mevcut yetki kontrolü.

## Mülk testi
1. /evolustur 35000 ile dış dünyada kapı önünde oluşturun. /evliste ve /evbilgi ID ile bakın.
2. /evinterior ID 1 (1–3 seçenek), /evgaraj ID park noktasında, /evfiyat ID fiyat. /evgit ID.
3. Normal karakter ile ev önünde Y: satın alma bankadan. Yetersiz bakiye, çift tıklama ve başka karakter denemesi.
4. Eve gir, Y ile çık, kilit, anahtar verme/geri alma (çevrimiçi oyuncu ID). Evin içinden kopup yeniden giriş.
5. Ev sahibi kira fiyatını ayarlayıp başka karakterle 7 gün kirala; kira sahibinin banka hesabına. Kilit ve erişim kontrolü.
6. Ev sahibi içerde su/hamburger/bandaj depoya koy/al, miktar sınırları. Depo doluyken satış red.
7. Mobilya 3 model, en fazla 10, sonuncuyu kaldır. Başka evlerde görünmemeli.
8. Garaj ayarlı evde yakındaki kendi boş aracı park et; dolu, yabancı veya uzaktaki araç red.
9. Ev boş ve kiracısız olduğunda devlete %50 satış. Yeniden başlat ve kayıt kontrolü.

## Admin testi
- /admin oyuncu ve mülk sekmeleri, ESC kapanışı, yetkisiz hesapta erişim red.
- /ahelp; /freeze /unfreeze /stats /checkinv /setcash /setbank /takeitem /fixveh /settime /setweather /setskin.
- /warn ID sebep /mute ID dakika /unmute ID /ban ID sebep /tempban ID dakika sebep /unban hesapID (ikinci test hesabı), /a mesaj /ann mesaj.
- Ban ve mute kaydını yeniden bağlantıda dene. Kritik işlemlerin admin_actions tablosunda kayıt kontrolü.

## Sınırlar
- Garaj fiziksel park noktasıdır; araç depolama/çağırma değil. Mobilya serbest editör değil, üç model ve son ekleneni silme.
- Ev satışı devlete, oyuncular arası sözleşmeli satış sonraki aşama. Kira 7 günlük ön ödemedir, otomatik yenileme yok.
- Ev admin yetkisi mevcut yönetici seviyesidir. Ban/uyarı/mute komutla çalışır. İzleme, jail, revive, rapor yönetimi, oyun içi yetki atama ve altı seviyeli rol sistemi henüz yok.
- CI sunucu/SQL smoke ve Pawn derlemesi gerçek CEF oyun içi testin yerine geçmez.
