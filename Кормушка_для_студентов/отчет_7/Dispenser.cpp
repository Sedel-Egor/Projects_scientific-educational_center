#include "Dispenser.h"

Dispenser::Dispenser(uint8_t servoPin, uint8_t hallPin, uint8_t dropIrPin, uint8_t stockIrPin)
    : _servoPin(servoPin), _hallPin(hallPin), _dropIrPin(dropIrPin), _stockIrPin(stockIrPin) {}

void Dispenser::begin() {
    pinMode(_hallPin, INPUT);
    pinMode(_dropIrPin, INPUT);
    pinMode(_stockIrPin, INPUT);

    _hallSum = 0;
    _hallSamples = 0;
    _lastSampleTime = millis();
    _state = State::CALIBRATING;

    _servo.setPeriodHertz(50);
    stopMotor();
}

void Dispenser::onEvent(EventCallback cb) {
    _callback = cb;
}

bool Dispenser::isBusy() const {
    return _state != State::IDLE;
}

bool Dispenser::dispense() {
    if (isBusy()) {
        return false;
    }

    _itemDropped = false;
    _magnetLeftStart = false;
    _state = State::ROTATING_FULL;
    _stateStartTime = millis();

    startMotor();
    return true;
}

void Dispenser::update() {
    if (_state == State::IDLE) {
        return;
    }

    uint32_t now = millis();

    if (_state == State::CALIBRATING) {
        if (now - _lastSampleTime >= CALIB_INTERVAL_MS) {
            _lastSampleTime = now;
            _hallSum += analogRead(_hallPin);
            _hallSamples++;

            if (_hallSamples >= CALIB_SAMPLES_COUNT) {
                _hallBaseline = _hallSum / CALIB_SAMPLES_COUNT;
                _state = State::IDLE;
            }
        }
        return;
    }

    uint32_t elapsed = now - _stateStartTime;

    if (!_itemDropped && isDropSensorTriggered()) {
        _itemDropped = true;
    }

    switch (_state) {
        case State::ROTATING_FULL: {
            if (!_magnetLeftStart && elapsed >= HALL_BLIND_MS) {
                if (!isMagnetDetected()) {
                    _magnetLeftStart = true;
                }
            }

            if (_magnetLeftStart && isMagnetDetected()) {
                if (_itemDropped) {
                    stopMotor();
                    _state = State::SETTLING;
                    _stateStartTime = now;
                } else {
                    _state = State::ROTATING_QUARTER;
                    _stateStartTime = now;
                }
                return;
            }

            if (elapsed >= FULL_TIMEOUT_MS) {
                stopMotor();
                finish(DispenseResult::ERROR_TIMEOUT);
            }
            break;
        }

        case State::ROTATING_QUARTER: {
            if (_itemDropped || elapsed >= QUARTER_TURN_MS) {
                stopMotor();
                _state = State::SETTLING;
                _stateStartTime = now;
            }
            break;
        }

        case State::SETTLING: {
            if (elapsed >= SETTLE_TIME_MS) {
                if (!_itemDropped) {
                    finish(DispenseResult::ERROR_NOT_DROPPED);
                } else if (isStockPresent()) {
                    finish(DispenseResult::SUCCESS_HAS_MORE);
                } else {
                    finish(DispenseResult::SUCCESS_EMPTY);
                }
            }
            break;
        }

        default:
            break;
    }
}

void Dispenser::startMotor() {
    if (!_servo.attached()) {
        _servo.attach(_servoPin, 500, 2500);
    }
    _servo.writeMicroseconds(SERVO_CCW_US);
}

void Dispenser::stopMotor() {
    if (_servo.attached()) {
        _servo.writeMicroseconds(SERVO_STOP_US);
        _servo.detach();
    }
}

void Dispenser::finish(DispenseResult result) {
    _state = State::IDLE;
    if (_callback) {
        _callback(result);
    }
}

bool Dispenser::isMagnetDetected() const {
    int val = analogRead(_hallPin);
    return abs(val - _hallBaseline) > HALL_THRESHOLD;
}

bool Dispenser::isDropSensorTriggered() const {
    return digitalRead(_dropIrPin) == LOW;
}

bool Dispenser::isStockPresent() const {
    return digitalRead(_stockIrPin) == LOW;
}

