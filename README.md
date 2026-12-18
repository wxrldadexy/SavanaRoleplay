# Savana Roleplay • v0.1.0-dev
Orijinal Los Santos hard roleplay gamemode temeli. Günümüz, Türkçe, whitelist.
Bu geliştirme sürümüdür; üretim ortamına hazır olduğu iddia edilmez.

## İçerik
- open.mp Pawn modüler kaynak: config, database, sessions, auth.
- MySQL R41-4 sürüm numaralı schema migration.
- bcrypt maliyet 12, 12–64 karakter; bekleyen whitelist ile yeni hesap kaydı.
- Asenkron işlerde oturum nesli kontrolü; giriş süresi ve deneme sınırı.
- Onaysız hesapların spawn/komut/sohbet erişimi kapalı.
- Onaylı hesap yalnızca izole, dondurulmuş geliştirme alanına girer. Karakter sistemi v0.2.
- Türkçe eski SA-MP istemci uyumluluğu için oyun mesajlarında ASCII yazım.

## Yerel kurulum (Windows)
1. Resmi open.mp Windows x86 sunucu paketini aç. R41-4 MySQL eklentisi ve
   bcrypt-samp 2.2.3 uygun Windows x86 DLL'lerini ve include dosyalarını
   kendi resmi yayınlarından kur (bunlar repoda dağıtılmıyor).
2. Ayrı bir MySQL/MariaDB geliştirme veritabanı `savana` oluştur.
   Yönetici hesabıyla `sql/001_core.sql` dosyasını uygula.
3. Ayrı uygulama kullanıcısı oluştur ve yalnızca
   schema_migrations SELECT, accounts SELECT ve account_name/password_hash INSERT
   yetkilerini ver. Whitelist yetkisini verme. DB şifresini commit etme.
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
