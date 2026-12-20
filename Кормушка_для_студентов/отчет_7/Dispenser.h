#pragma once
#include <Arduino.h>
#include <ESP32Servo.h>

enum class DispenseResult {
    NONE,
    SUCCESS_HAS_MORE,   // Вкусняшка выдана, следующая на месте
    SUCCESS_EMPTY,      // Вкусняшка выдана, но ячейка опустела
    ERROR_NOT_DROPPED,  // Оборот + доворот выполнены, падения не было
    ERROR_TIMEOUT       // Датчик Холла не зафиксировал полный оборот (заклинивание)
};

class Dispenser {
public:
    using EventCallback = void (*)(DispenseResult result);

    Dispenser(uint8_t servoPin, uint8_t hallPin, uint8_t dropIrPin, uint8_t stockIrPin);

    void begin();
    void update(); // Вызывать в каждом цикле loop()

    bool dispense(); // Вернёт false, если идёт калибровка или выдача
    bool isBusy() const;
    void onEvent(EventCallback cb);

private:
    enum class State {
        CALIBRATING,
        IDLE,
        ROTATING_FULL,
        ROTATING_QUARTER,
        SETTLING
    };

    uint8_t _servoPin;
    uint8_t _hallPin;
    uint8_t _dropIrPin;
    uint8_t _stockIrPin;

    Servo _servo;
    State _state = State::CALIBRATING;
    EventCallback _callback = nullptr;

    uint32_t _stateStartTime = 0;
    uint32_t _lastSampleTime = 0;
    long _hallSum = 0;
    uint8_t _hallSamples = 0;
    int _hallBaseline = 2048;

    bool _magnetLeftStart = false;
    bool _itemDropped = false;

    static constexpr int SERVO_STOP_US = 1500;
    static constexpr int SERVO_CCW_US  = 2000;
    static constexpr int HALL_THRESHOLD = 250;

    static constexpr uint8_t CALIB_SAMPLES_COUNT = 20;
    static constexpr uint32_t CALIB_INTERVAL_MS  = 5;
    static constexpr uint32_t HALL_BLIND_MS      = 350;
    static constexpr uint32_t FULL_TIMEOUT_MS    = 3500;
    static constexpr uint32_t QUARTER_TURN_MS    = 320;
    static constexpr uint32_t SETTLE_TIME_MS     = 200;

    void startMotor();
    void stopMotor();
    void finish(DispenseResult result);
    bool isMagnetDetected() const;
    bool isDropSensorTriggered() const;
    bool isStockPresent() const;
};
