#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ESP32Servo.h>
#include <AsyncTelegram2.h>

Servo myServo;
const int servoPin = 13;
const int STOP_VALUE = 90;
const int MAX_CCW_SPEED = 0;
const int ONE_TURN_MS = 780;

const char* WIFI_SSID = "Redmi 12";
const char* WIFI_PASSWORD = "1234567890";
const char* BOT_TOKEN = "";

const int64_t ADMIN_GROUP_ID = -5531568639LL;

WiFiClientSecure client;
AsyncTelegram2 myBot(client);

const char* massifOfEasy[] = {
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/easy/1.jpg?raw=true",
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/easy/2.jpg?raw=true",
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/easy/3.jpg?raw=true"
};

const char* massifOfNorm[] = {
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/norm/1.jpg?raw=true",
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/norm/2.jpg?raw=true",
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/norm/3.jpg?raw=true"
};

const char* massifOfHard[] = {
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/hard/1.jpg?raw=true",
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/hard/2.jpg?raw=true",
  "https://github.com/Sedel-Egor/Zadachki_new/blob/main/hard/3.jpg?raw=true"
};

void rotateOneTurnCCW() {
  Serial.println("Старт оборота...");
  myServo.write(MAX_CCW_SPEED);
  delay(ONE_TURN_MS);
  myServo.write(STOP_VALUE);
  Serial.println("Оборот завершен.");
}

void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);
  myServo.attach(servoPin, 500, 2400);
  myServo.write(STOP_VALUE);

  randomSeed(analogRead(36));

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Подключение к WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi подключен! IP: " + WiFi.localIP().toString());

  configTime(0, 0, "pool.ntp.org");

  client.setInsecure();
  myBot.setUpdateTime(1000);
  myBot.setTelegramToken(BOT_TOKEN);

  Serial.print("Проверка связи с Telegram... ");
  if (myBot.begin()) {
    Serial.println("Успешно!");
  } else {
    Serial.println("Ошибка подключения!");
  }
}

void loop() {
  TBMessage msg;

  if (myBot.getNewMessage(msg)) {
    String text = msg.text;
    int randomIndex = random(0, 3);

    if (text == "/start") {
      myBot.sendMessage(msg, "👋Начинаем проверку знаний...📚 Выбирай уровень: /easy, /norm, /hard");
    } 
    else if (text == "/easy") {
      myBot.sendPhoto(msg, massifOfEasy[randomIndex], "это легкое задание");
    } 
    else if (text == "/norm") {
      myBot.sendPhoto(msg, massifOfNorm[randomIndex], "это нормальное задание");
    } 
    else if (text == "/hard") {
      myBot.sendPhoto(msg, massifOfHard[randomIndex], "это сложное задание");
    } 
    else if (text == "/answer") {
      myBot.sendMessage(msg, "Держи вкусняшку");
      rotateOneTurnCCW();
    }

    if (msg.chatId != ADMIN_GROUP_ID) {
      String userInfo = "👤 Новое сообщение боту:\n";
      userInfo += "Имя: " + msg.sender.firstName + " " + msg.sender.lastName + "\n";
      userInfo += "Username: @" + msg.sender.username + "\n";
      userInfo += "ID пользователя: " + String(msg.sender.id) + "\n";
      userInfo += "ID чата: " + String(msg.chatId) + "\n";
      userInfo += "Время (Unix): " + String(msg.date) + "\n";
      userInfo += "Текст: " + text;

      Serial.println("-------------------------");
      Serial.println(userInfo);

      myBot.sendTo(ADMIN_GROUP_ID, userInfo);
    }
  }
}
