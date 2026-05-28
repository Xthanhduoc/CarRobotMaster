#include "bsp_main.h"
#include <Arduino.h>
#include <NewPing.h>
#include "mode_config.h"

static SemaphoreHandle_t timerSemaphore = NULL;
hw_timer_t * timer = NULL;
PID::PID_Parameters pid_left_params = {15, 0, 0, 0, 0, 0, 0};
PID::PID_Parameters pid_right_params = {15, 0, 0, 0, 0, 0, 0};

static uint8_t ir_data = 0, blink = 0, state = 0, motion = 0;
static car_mode_t mode = gamepad_control;
static uint8_t servo_data_send[3] = {0};
static uint16_t pwm_left = 0, pwm_right = 0;
static uint16_t speed_left = 300, speed_right = 300;
static uint8_t angle = 90;
uint32_t elapsed_time = 0, elapsed_time_button = 0;
float m1_rpm = 0, m2_rpm = 0;
float left_speed = 0, right_speed = 0;
int32_t pre_counter_left = 0, pre_counter_right = 0;
int32_t counter_left = 0, counter_right = 0;
int32_t dif = 0;

#if defined(USE_ULTRASONIC_SENSOR)
static NewPing sonar(TRIGGER_Pin, ECHO_Pin, max_distance);
#endif
static Master master;
static Peripheral periph;
static gamepad_key gamepad;
extern gamepad_key::GamepadState currentState;
// extern BLE_GamepadState BLEState;

#ifdef BN02_4Wheels
static Motor motor_front_left(MOTOR_M1_Plus_Pin, MOTOR_M1_Minus_Pin, 4, 5);
static Motor motor_front_right(MOTOR_M2_Plus_Pin, MOTOR_M2_Minus_Pin, 6, 7);
#endif
static Motor motor_left(MOTOR_E1_Plus_Pin, MOTOR_E1_Minus_Pin, 0, 1);
static Motor motor_right(MOTOR_E2_Plus_Pin, MOTOR_E2_Minus_Pin, 2, 3);
static Encoder encoder_left(ENCODER_E1A_Pin, ENCODER_E1B_Pin);
static Encoder encoder_right(ENCODER_E2A_Pin, ENCODER_E2B_Pin);
static PID pid_left;
static PID pid_right;

void IRAM_ATTR onTimer() {
    xSemaphoreGiveFromISR(timerSemaphore, NULL);
}

static void Task_PID_Compute(void* parameter) {

    for (;;) 
    {
        // Core 0 có thể làm thêm các việc khác như tính vận tốc ở đây
        // Hoặc đơn giản là nghỉ để nhường chỗ cho các tác vụ hệ thống (Wifi/BT)
        if (xSemaphoreTake(timerSemaphore, portMAX_DELAY) == pdTRUE) 
        {
            counter_left = encoder_left.RPM();
            counter_right = encoder_right.RPM();

            m1_rpm = (float)((counter_left - pre_counter_left)*100*60) / (3*4*90);
            m2_rpm = (float)((counter_right - pre_counter_right)*100*60) / (3*4*90);

            // dif = abs(counter_left - pre_counter_left) + abs(counter_right - pre_counter_right);

            pwm_left = pid_left.PID_Compute(&pid_left_params, left_speed, m1_rpm);
            pwm_right = pid_right.PID_Compute(&pid_right_params, right_speed, m2_rpm);

            pre_counter_left = counter_left;
            pre_counter_right = counter_right;
            // Serial.print("Left RPM: ");
            // Serial.print(m1_rpm);   
            // Serial.print(" | Right RPM: ");
            // Serial.println(m1_rpm);
        }
    }
}

void bsp_initialize()
{
    // BLE_gamepad_initialize();
    Serial.begin(115200);
#if defined(BN02_4Wheels)
    motor_front_left.initialize();
    motor_front_right.initialize();
    motor_front_left.control(STOP, 0);
    motor_front_right.control(STOP, 0);
#endif
    motor_left.initialize();
    motor_right.initialize();
    motor_left.control(STOP, 0);
    motor_right.control(STOP, 0);

    master.beginI2C(I2C_SDA_PIN, I2C_SCL_PIN);
    master.beginUART(Serial1, TX_PIN, RX_PIN, 115200);

    gamepad.Initialize();
    periph.Periph_Initialize(IR|servo|WS2812B, INIT);

    // encoder_left.initialize();
    // encoder_right.initialize();

    // encoder_left.attachFull();
    // encoder_right.attachFull();

    // timerSemaphore = xSemaphoreCreateBinary();
    // timer = timerBegin(0, 80, true); 
    // timerAttachInterrupt(timer, &onTimer, true);
    // timerAlarmWrite(timer, 10000, true);
    // timerAlarmEnable(timer);

    periph.Servo_SetAngle(SERVO_S1, angle);
    periph.SetRGBColor(0, 255, 50);  // Red color
    // xTaskCreatePinnedToCore(
    //     Task_PID_Compute,   
    //     "Task_PID_Compute", 
    //     4096,          // Stack size
    //     NULL,          
    //     5,             // Độ ưu tiên cao
    //     NULL,          
    //     0              // Chạy trên Core 0
    // );
}

void bsp_car_move_forward(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(FORWARD, pulse_left);
    motor_right.control(FORWARD, pulse_right);
#if defined(BN02_4Wheels)
    motor_front_left.control(FORWARD, pulse_left);
    motor_front_right.control(FORWARD, pulse_right);
#endif
}

void bsp_car_move_backward(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(BACKWARD, pulse_left);
    motor_right.control(BACKWARD, pulse_right);
#if defined(BN02_4Wheels)
    motor_front_left.control(BACKWARD, pulse_left);
    motor_front_right.control(BACKWARD, pulse_right);
#endif
}

void bsp_car_stop(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(STOP, pulse_left);
    motor_right.control(STOP, pulse_right);
#if defined(BN02_4Wheels)
    motor_front_left.control(STOP, pulse_left);
    motor_front_right.control(STOP, pulse_right);
#endif
}

void bsp_car_turn_left(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(BACKWARD, pulse_left);
    motor_right.control(FORWARD, pulse_right);
#if defined(BN02_4Wheels)
    motor_front_left.control(BACKWARD, pulse_left);  
    motor_front_right.control(FORWARD, pulse_right);
#endif
}

void bsp_car_turn_right(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(FORWARD, pulse_left);
    motor_right.control(BACKWARD, pulse_right);
#if defined(BN02_4Wheels)
    motor_front_left.control(FORWARD, pulse_left);
    motor_front_right.control(BACKWARD, pulse_right);
#endif
}

#if defined(USE_MECANUM_WHEELS)
void bsp_car_strafe_left(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(BACKWARD, pulse_left);
    motor_right.control(FORWARD, pulse_right);
    motor_front_left.control(FORWARD, pulse_left);
    motor_front_right.control(BACKWARD, pulse_right);
}

void bsp_car_strafe_right(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(FORWARD, pulse_left);
    motor_right.control(BACKWARD, pulse_right);
    motor_front_left.control(BACKWARD, pulse_left);
    motor_front_right.control(FORWARD, pulse_right);
}

void bsp_car_diagonal_forward_left(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(FORWARD, pulse_left);
    motor_right.control(STOP, pulse_right);
    motor_front_left.control(STOP, pulse_left);
    motor_front_right.control(FORWARD, pulse_right);
}

void bsp_car_diagonal_forward_right(uint16_t pulse_left, uint16_t pulse_right)
{
    motor_left.control(STOP, pulse_left);
    motor_right.control(FORWARD, pulse_right);
    motor_front_left.control(FORWARD, pulse_left);
    motor_front_right.control(STOP, pulse_right);
}
#endif

#if defined(USE_ULTRASONIC_SENSOR)
uint16_t bsp_get_distance() {
    uint16_t distance;
    delay(30);

    distance = sonar.ping_cm();

    if(distance == 0) distance = 100;

    return distance;
}
#endif
void bsp_control_mode()
{
    // Implement control mode logic here
    switch(motion)
    {
        case 'u':
            bsp_car_move_forward(800, 800);
            break;
        case 'd':
            bsp_car_move_backward(800, 800);
            break;
        case 'l':
            bsp_car_turn_left(800, 800);
            break;
        case 'r':
            bsp_car_turn_right(800, 800);
            break;
        case 'o':
            bsp_car_stop(800, 800);
            break;
        default:
            break;
    }
}

void bsp_gamepad_control_mode()
{
    uint16_t distance = bsp_get_distance();
    if(distance < 20) {
        if(currentState.rightJoyX < -30000) {
            // left_speed = 80;
            // right_speed = 80;
            bsp_car_move_backward(speed_left, speed_right);
        }
        else bsp_car_stop(speed_left, speed_right);
    }
    else {
        if(currentState.rightJoyX > 30000) {
            // left_speed = 80;
            // right_speed = 80;
            bsp_car_move_forward(speed_left, speed_right);
        } else if(currentState.rightJoyX < -30000) {
            // left_speed = 80;
            // right_speed = 80;
            bsp_car_move_backward(speed_left, speed_right);
        } else if(currentState.rightJoyY > 30000) {
            // left_speed = 80;
            // right_speed = 80;
            bsp_car_turn_right(speed_left, speed_right);
        } else if(currentState.rightJoyY < -30000) {
            // left_speed = 80;
            // right_speed = 80;
            bsp_car_turn_left(speed_left, speed_right);
        }
        else {
            // left_speed = 80;
            // right_speed = 80;
            bsp_car_stop(speed_left, speed_right);
        }
#if defined(USE_MECANUM_WHEELS)
        if(currentState.leftJoyY > 30000) {
            bsp_car_strafe_right(speed_left, speed_right);
        } else if(currentState.leftJoyY < -30000) {
            bsp_car_strafe_left(speed_left, speed_right);
        }
        else if(currentState.leftJoyX > 30000) {
            bsp_car_diagonal_forward_right(speed_left, speed_right);
        } else if(currentState.leftJoyX < -30000) {
            bsp_car_diagonal_forward_left(speed_left, speed_right);
        }
#endif
    }
}

void bsp_ble_gamepad_control_mode()
{
    // if(BLEState.leftJoyX > 490 && (BLEState.leftJoyY < 300 && BLEState.leftJoyY > -300)) {
    //     bsp_car_move_forward(200, 200);
    // } else if(BLEState.leftJoyX < -490 && (BLEState.leftJoyY < 300 && BLEState.leftJoyY > -300) ) {
    //     bsp_car_move_backward(200, 200);
    // } else if(BLEState.leftJoyY > 490 && (BLEState.leftJoyX < 300 && BLEState.leftJoyX > -300)) {
    //     bsp_car_turn_right(200, 200);
    // } else if(BLEState.leftJoyY < -490 && (BLEState.leftJoyX < 300 && BLEState.leftJoyX > -300)) {
    //     bsp_car_turn_left(200, 200);
    // }
    // else {
    //     bsp_car_stop(200, 200);
    // }
}

void bsp_line_detect_mode()
{
    switch(ir_data) 
    {
        case 0b00000:
            break;
        case 0b00001:
            bsp_car_turn_left(60, 60);
            break;
        case 0b00010:
            break;
        case 0b00011:
            bsp_car_turn_left(60, 60);
            break;
        case 0b00100:
            break;
        case 0b00101:
            break;
        case 0b00110:
            break;
        case 0b00111:
            bsp_car_turn_left(60, 60);
            break;
        case 0b01000:
            break;
        case 0b01001:
            break;
        case 0b01010:
            break;
        case 0b01011:
            break;
        case 0b01100:
            break;
        case 0b01101:
            break;
        case 0b01110:
            break;
        case 0b01111:
            bsp_car_turn_left(60, 60);
            break;
        case 0b10000:
            bsp_car_turn_right(60, 60);
            break;
        case 0b10001:
            bsp_car_move_forward(120, 120);
            break;
        case 0b10010:
            break;
        case 0b10011:
            bsp_car_turn_left(60, 60); 
            break;
        case 0b10100:
            break;
        case 0b10101:
            break;
        case 0b10110:
            break;
        case 0b10111: 
            bsp_car_turn_left(60, 60);   
            break;
        case 0b11000:
            bsp_car_turn_right(60, 60);
            break;
        case 0b11001:
            bsp_car_turn_right(60, 60);
            break;
        case 0b11010:
            break;
        case 0b11011:
            bsp_car_move_forward(120, 120);
            break;
        case 0b11100:
            bsp_car_turn_right(60, 60);
            break;
        case 0b11101:
            bsp_car_turn_right(60, 60);
            break;
        case 0b11110:
            bsp_car_turn_right(60, 60);
            break;
        case 0b11111: 
            break;
        default:
            break;
    }
}

void bsp_cling_to_obstacle_mode()
{
    // Implement cling to obstacle mode logic here
    uint16_t distance = bsp_get_distance();
    if (distance > 20 && distance < 40) {
        do {
            bsp_car_move_forward(300, 300);
            distance = bsp_get_distance();
            delay(20);
        } while(distance >= 20 && distance < 40);
    }
    if (distance < 10) {
        do {
            bsp_car_move_backward(300, 300);
            distance = bsp_get_distance();
            delay(20);
        } while(distance <= 10);
    }
    bsp_car_stop(300, 300);
    delay(300);
}

void bsp_detect_obstacle_mode()
{
    // Implement detect obstacle mode logic here
    uint16_t distance = bsp_get_distance();
    if(distance < 20) {
        periph.SetRGBColor(255, 0, 0); // Red for close obstacle
        bsp_car_stop(300, 300);
        do {
            bsp_car_move_backward(300, 300);
            distance = bsp_get_distance();
        } while(distance < 20);
        bsp_car_stop(300, 300);
        delay(300);
        bsp_car_turn_left(300, 300);
        delay(500);
        bsp_car_stop(300, 300);
        delay(300);
    } else {
        periph.SetRGBColor(0, 255, 0); // Green for clear path
        bsp_car_move_forward(300, 300);
    }
}

void bsp_main()
{
    uint32_t current_time = millis();
    master.I2CrequestFrom(ir_controller_slave_address, 1, &ir_data);
    // BLE_gamepad_getStart();
    gamepad.start_transfer();
    if(mode == gamepad_control)
    {
        bsp_gamepad_control_mode();
        // bsp_ble_gamepad_control_mode();
        // bsp_control_mode();
    }
    else if(mode == cling_obstacle)
    {
        bsp_cling_to_obstacle_mode();
    }
    else if (mode == detect_obstacle)
    {
        bsp_detect_obstacle_mode();
    }
    delay(10);
    uint8_t ir_key = periph.Get_IR_Code();
    if(ir_key == '0' || (currentState.buttonsByte3 & A)) {
        mode = gamepad_control;
    }
    else if(ir_key == '1') {
        periph.Servo_SetAngle(SERVO_S1, 0);
    }
    else if(ir_key == '2') {
        periph.Servo_SetAngle(SERVO_S1, 180);
    }
    else if(ir_key == '3') {
        periph.Buzzer_On();
    }
    else if(ir_key == '4') {
        blink = 1;
    }
    else if(ir_key == '5') {
        mode = ir_control;
    }
    else if(ir_key == 'U')
    {
        motion = 'u';
    }
    else if(ir_key == 'D')
    {
        motion = 'd';
    }
    else if(ir_key == 'L')
    {
        motion = 'l';
    }
    else if(ir_key == 'R')
    {
        motion = 'r';
    }
    else if(ir_key == 'O')
    {
        motion = 'o';
    }
    
    if(blink && !ir_key)
    {
        if(current_time - elapsed_time >= 300) 
        {
            elapsed_time = current_time;
            state = !state; // Toggle the state between ON and OFF
            if(state) {
                periph.SetRGBColor(255, 0, 0); // Set a random color when turning ON
            }
            else {
                periph.SetRGBColor(0, 0, 255); // Turn off the RGB LED when turning OFF
            }
        }
    }

    if((currentState.buttonsByte3 & R1) && (current_time - elapsed_time_button >= 1000))
    {
        elapsed_time_button = current_time;
        speed_left += 100;
        speed_right += 100;
        if(speed_left > 800) speed_left = 800;
        if(speed_right > 800) speed_right = 800;
    }
    else if((currentState.buttonsByte3 & L1) && (current_time - elapsed_time_button >= 1000))
    {
        elapsed_time_button = current_time;
        speed_left -= 100;
        speed_right -= 100;
        if(speed_left < 300) speed_left = 300;
        if(speed_right < 300) speed_right = 300;
    }
    else if((currentState.buttonsByte2 & DOWN) && (current_time - elapsed_time_button >= 1000))
    {
        if(angle < 0) angle = 0;
        periph.Servo_SetAngle(SERVO_S1, (angle-1) < 0 ? 0 : angle--);
    }
    else if((currentState.buttonsByte2 & UP) && (current_time - elapsed_time_button >= 1000))
    {
        if(angle > 180) angle = 180;
        periph.Servo_SetAngle(SERVO_S1, (angle+1) > 180 ? 180 : angle++);
    }
    else if(currentState.buttonsByte3 & X)
    {
        mode = cling_obstacle;
    }
    else if(currentState.buttonsByte3 & Y)
    {
        mode = detect_obstacle;
    }
    
    // bsp_car_move_forward(150);
    // delay(2000);
    // bsp_car_turn_left(150);
    // delay(2000);
    // bsp_car_turn_right(150);
    // delay(2000);
    // bsp_car_stop(200);
    // delay(2000);
    delay(1);
}