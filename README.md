
# Proje Özeti

Bu proje, bir gömülü cihaz (ESP8266) ile masaüstü bir uygulama arasında çift yönlü WebSocket iletişimi kuran örnek bir sistem sunar. Amaç, gömülü cihazdan telemetri almak, uygulama üzerinden komut göndermek ve eşleştirme/bağlantı yönetimini basitçe göstermektir.

Genel mimari
- Gömülü taraf: ESP8266 çalıştıran bir yazılım; Access Point (AP) olarak davranır, bir WebSocket sunucusu barındırır ve bir buton ile bir LED üzerinden durum gösterir. Tek bir istemci (cihaz) ile eşleştirme yapılır.
- Masaüstü tarafı: Electron tabanlı basit bir uygulama; WebSocket ile ESP'ye bağlanır, gelen telemetri ve mesajları gösterir, butonlarla kontrol komutları gönderir.

Öne çıkan özellikler
- AP başlangıçta gizli moda alınır (cihaz ağ listelerinde görünmez). Butona basıldığında AP görünür hale gelir ve eşleştirme için hazır olur.
- Eşleştirme başarılı olduğunda AP tekrar gizlenir ve cihaz ile sadece tek bir istemci arasında bağlantı korunur.
- IP yapılandırması dinamik DHCP üzerindendir (statik IP ataması yapılmaz).
- Bağlandıktan sonra gömülü cihaz, bağlı istemciye yüksek frekansta telemetri (örnek veri) gönderir.
- Uygulama, bağlantı durumu, gelen mesajlar ve gönderilen komutlar için görsel geri bildirim sağlar.

Kurulum ve çalıştırma (genel adımlar)
1. Gömülü cihaz tarafı
- Gömülü yazılımı geliştirme aracıyla (ör. Arduino IDE) kart tanımını yükleyin ve hedef kartı seçin.
- Kaynağı cihazınıza yükleyin. Seri monitörü 115200 baud ile açarak logları takip edin.

2. Cihaza bağlanma
- Cihazın AP'si ilk başta gizlidir; fiziksel butona bir kez basarak AP'yi görünür yapın.
- Wi‑Fi listesinde cihaz görünür hale geldiğinde, bağlanacak cihaz bu ağa katılabilir (şifre cihazda tanımlıdır).

3. Masaüstü uygulaması
- Proje kökünde bağımlılıkları yükleyin (ör. `npm install`) ve uygulamayı başlatın (ör. `npx electron .`).
- Uygulama açıldığında WebSocket URL'sini kullanarak cihaza bağlanın (AP modu kullanılıyorsa cihazın tipik IP'si DHCP ile atanır; varsayılan örneklerde 192.168.4.1 olabilir).

Protokol ve komutlar
- Gömülü cihaz → Uygulama: JSON formatında telemetri ve buton olayları (örnek: {"type":"telemetry","value":...}).
- Uygulama → Gömülü cihaz: kısa metin komutları (örnek: `TAKEOFF`, `HOLD_ALT`, `LAND`). Gömülü cihaz bu komutları alıp ACK döner.

Donanım ve pin notları
- LED: genellikle yerleşik LED GPIO2 üzerinde bulunur; bazı kartlarda ters lojik olabilir (LOW = ON).
- Buton: kullanılan modüle göre bazı pinler erişilemeyebilir. Eğer buton çalışmıyorsa, daha yaygın erişilebilen pinleri kullanın ve buton pinini kaynaktaki ayarda güncelleyin.

Davranış ayrıntıları
- Başlangıç: LED hızlı yanıp söner, AP gizli.
- Butona basma: LED sabit yanar ve AP görünür hale gelir — eşleştirme için hazır.
- Bir cihaz bağlandığında: LED yavaş yanıp sönmeye başlar, AP tekrar gizlenir ve yalnızca o cihaza telemetri gönderilir.
- Bağlantı bitince cihaz önceki durumuna döner.

Hata ayıklama ve ipuçları
- Seri monitör: cihazın işlemlerini, gelen komutları ve ACK'leri görmek için seri monitörü açık tutun (115200 baud).
- Bağlantı reddediliyorsa: cihaz aynı anda yalnızca bir istemci kabul eder; ikinci bağlantı denemeleri `BUSY` yanıtı alır.
- Kütüphane uyumsuzluğu veya derleme sorunları olursa, kullanılan WebSocket/ESP kütüphane sürümlerini kontrol edin.

Güvenlik ve dikkat edilmesi gerekenler
- Bu örnek temel bir prototip amacı taşır. Üretim ortamları için yetkilendirme, şifreleme ve güvenli eşleştirme mekanizmaları eklemeniz gerekir.

İleri geliştirme önerileri
- Telemetri verilerini gerçek zamanlı grafikle görselleştirme.
- Eşleştirme işlemine kısa zaman sınırlaması veya PIN doğrulama eklenmesi.
- Bir merkezi sunucu üzerinden ESP'leri ve bağlantıları yönetme.

