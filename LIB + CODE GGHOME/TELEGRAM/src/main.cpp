/*
  =======================================================
  ESP32 Motion Detector - Blynk & Telegram
  -------------------------------------------------------
  - Đọc dữ liệu từ cảm biến chuyển động HC-SR501
  - Bật LED ảo trên Blynk khi phát hiện chuyển động
  - Gửi thông báo Telegram nếu phát hiện chuyển động
  - Ghi log sự kiện lên Blynk Terminal
  - Giữ trạng thái để phát hiện rising/falling edge
  =======================================================
*/

//======================================================//
//================= CẤU HÌNH BLYNK ====================//
//======================================================//
#define BLYNK_TEMPLATE_ID   "TMPL6ssl5Ulsw"  
#define BLYNK_TEMPLATE_NAME "DETAI3"         
#define BLYNK_AUTH_TOKEN    "sPkSIJ4sbY0A-5H_imvPttzl0RGHEyuo" 

//======================================================//
//================== THƯ VIỆN CẦN THIẾT ================//
//======================================================//
#include <WiFi.h>              
#include <WiFiClient.h>        
#include <BlynkSimpleEsp32.h>  
#include <HTTPClient.h>        

//======================================================//
//================== CẤU HÌNH WIFI ====================//
//======================================================//
char ssid[] = "Yen Nhi";       
char pass[] = "Nhi19112009";   

//======================================================//
//================== CẤU HÌNH CẢM BIẾN =================//
//======================================================//
#define PIR_PIN 13             // Chân GPIO nối với cảm biến chuyển động HC-SR501
int lastState = LOW;           // Lưu trạng thái PIR của vòng lặp trước để phát hiện rising/falling edge
int motionCount = 0;           // Đếm số lần phát hiện chuyển động

//======================================================//
//================== WIDGET BLYNK =====================//
//======================================================//
WidgetTerminal terminal(V1); // Terminal hiển thị thông báo trạng thái trên App Blynk
WidgetLED led1(V0);          // LED ảo hiển thị trạng thái (bật khi phát hiện chuyển động)

//======================================================//
//================== CẤU HÌNH TELEGRAM BOT ============//
//======================================================//
String botToken = "8217182097:AAE5C0kyT9k-sD-rqDM9M6GTTDAsrQvK2VE"; // Token Telegram bot
String chatID   = "7914024919";  // Chat ID của người nhận thông báo
unsigned long lastNotify    = 0;  // Thời điểm gửi thông báo lần cuối (ms)
unsigned long notifyInterval = 5000; // Khoảng thời gian tối thiểu giữa các thông báo (ms)

//======================================================//
//================== HÀM GỬI TELEGRAM ==================//
//======================================================//
/*
  Hàm: sendTelegram
  Mục đích:
    - Gửi tin nhắn về Telegram khi phát hiện chuyển động
  Tham số:
    - message: nội dung tin nhắn
  Hoạt động:
    - Kiểm tra ESP32 có kết nối WiFi không
    - Nếu có, tạo HTTP request gửi tin nhắn
    - In thông báo kết quả lên Serial
*/
void sendTelegram(String message) {
  if (WiFi.status() == WL_CONNECTED) {   // Chỉ gửi nếu WiFi đang kết nối
    HTTPClient http;                     // Tạo đối tượng HTTPClient
    String url = "https://api.telegram.org/bot" + botToken +
                 "/sendMessage?chat_id=" + chatID + "&text=" + message;
    http.begin(url);                     // Khởi tạo URL
    int httpCode = http.GET();           // Gửi GET request
    if (httpCode > 0)                    // Kiểm tra mã trả về
      Serial.println("Telegram message sent successfully");
    else
      Serial.println("Error sending Telegram message");
    http.end();                          // Giải phóng HTTPClient
  }
}

//======================================================//
//================== HÀM SETUP ========================//
//======================================================//
/*
  Hàm: setup
  Mục đích:
    - Khởi tạo Serial để debug
    - Khởi tạo chân PIR
    - Kết nối Blynk
    - In thông báo thiết bị đã sẵn sàng
*/
void setup() {
  Serial.begin(115200);      // Khởi tạo Serial monitor tốc độ 115200 baud
  pinMode(PIR_PIN, INPUT);   // PIR input

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass); // Kết nối Blynk với ESP32

  Serial.println("Bắt đầu test HC-SR501 với ESP32 + Blynk...");
  terminal.println("Thiết bị đã khởi động..."); // Gửi thông báo lên Terminal Blynk
  terminal.flush();                                // Đảm bảo terminal cập nhật ngay
}

//======================================================//
//================== HÀM LOOP =========================//
//======================================================//
/*
  Hàm: loop
  Mục đích:
    - Đọc trạng thái cảm biến PIR
    - Bật LED ảo khi phát hiện chuyển động
    - Gửi thông báo Telegram nếu đủ khoảng thời gian
    - Hiển thị thông báo lên Terminal Blynk
    - Giữ trạng thái để phát hiện rising/falling edge
*/
void loop() {
  Blynk.run(); // Chạy Blynk, cập nhật widget

  int pirState = digitalRead(PIR_PIN); // Đọc trạng thái cảm biến PIR (HIGH = phát hiện chuyển động)

  // Xử lý khi phát hiện chuyển động lần đầu (rising edge)
  if (pirState == HIGH && lastState == LOW) {
    motionCount++;  // Tăng số lần phát hiện
    Serial.printf("Phát hiện chuyển động! Lần %d\n", motionCount);

    led1.on();  // Bật LED ảo
    terminal.printf("Phát hiện chuyển động! Lần %d\n", motionCount); // In lên terminal
    terminal.flush(); // Cập nhật ngay lập tức
    Blynk.logEvent("motion_detected", "Đã phát hiện chuyển động!"); // Gửi event log Blynk

    // Gửi thông báo Telegram nếu đủ khoảng thời gian
    if (millis() - lastNotify > notifyInterval) {
      sendTelegram("Đã phát hiện chuyển động! Lần " + String(motionCount));
      lastNotify = millis(); // Cập nhật thời điểm gửi thông báo
    }
  }

  // Xử lý khi chuyển động kết thúc (falling edge)
  if (pirState == LOW && lastState == HIGH) {
    Serial.println("Không phát hiện chuyển động");
    led1.off(); // Tắt LED ảo
    terminal.println("Không phát hiện chuyển động"); // In lên terminal
    terminal.flush(); // Cập nhật ngay lập tức
  }

  lastState = pirState; // Cập nhật trạng thái trước đó cho vòng lặp kế tiếp
  delay(100);           // Delay nhỏ để tránh flicker LED và giảm số lần check quá nhanh
}
