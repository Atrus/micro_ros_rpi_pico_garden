
#pragma GCC diagnostic ignored "-Woverlength-strings"
// vim: set textwidth=120
#include <stdio.h>
#include <stdbool.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/int32.h>
#include <std_msgs/msg/string.h>
#include <rmw_microros/rmw_microros.h>

#include "pico/stdlib.h"
#include "pico_uart_transports.h"


typedef enum {
    LED_OFF = 0,
    LED_ON = 1,
    LED_ERROR = 2,
    LED_INFO = 3,
    LED_WARNING = 4
} LedStatus;

const uint LED_PIN = 25;


rcl_subscription_t status_led_subscriber;
std_msgs__msg__Int32 status_led_msg;

void status_led_callback(const void *msgin)
{
    const std_msgs__msg__Int32 *msg = (const std_msgs__msg__Int32 *)msgin;

    switch ((LedStatus)msg->data) {
        case LED_OFF:
            gpio_put(LED_PIN, 0);
            break;
        case LED_ON:
            gpio_put(LED_PIN, 1);
            break;
        case LED_ERROR:
            // Blink fast for error
            for (int i = 0; i < 5; ++i) {
                gpio_put(LED_PIN, 1);
                sleep_ms(100);
                gpio_put(LED_PIN, 0);
                sleep_ms(100);
            }
            break;
        case LED_INFO:
            // Blink slow for info
            for (int i = 0; i < 2; ++i) {
                gpio_put(LED_PIN, 1);
                sleep_ms(400);
                gpio_put(LED_PIN, 0);
                sleep_ms(400);
            }
            break;
        case LED_WARNING:
            // Blink medium for warning
            for (int i = 0; i < 3; ++i) {
                gpio_put(LED_PIN, 1);
                sleep_ms(200);
                gpio_put(LED_PIN, 0);
                sleep_ms(200);
            }
            break;
        default:
            break;
    }
}


rcl_publisher_t temperature_publisher;
std_msgs__msg__Int32 msg;
rcl_publisher_t alive_publisher;
std_msgs__msg__String alive_msg;



void temperature_timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
    // Génère une température aléatoire entre 15 et 40
    int temp = 15 + (rand() % 26); // 15 à 40 inclus
    msg.data = temp;
    rcl_ret_t ret = rcl_publish(&temperature_publisher, &msg, NULL);
}

void alive_timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
    alive_msg.data.data = "PICO GARDEN Alive.";
    alive_msg.data.size = strlen(alive_msg.data.data);
    alive_msg.data.capacity = alive_msg.data.size + 1;
    rcl_ret_t ret = rcl_publish(&alive_publisher, &alive_msg, NULL);
}

int main() {
    
    rmw_uros_set_custom_transport(true, NULL, pico_serial_transport_open, pico_serial_transport_close, pico_serial_transport_write, pico_serial_transport_read);
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    rcl_timer_t timer, alive_timer;
    rcl_subscription_t status_led_subscriber;
    rcl_node_t node;
    rcl_allocator_t allocator = rcl_get_default_allocator();
    rclc_support_t support;
    rclc_executor_t executor;
    rclc_node_init_default(&node, "pico_node", "", &support);
    rclc_subscription_init_default(&status_led_subscriber, &node, ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32), "status_led");

    // Wait for agent successful ping for 2 minutes.
    const int timeout_ms = 1000;
    const uint8_t attempts = 120;
    rcl_ret_t ret = rmw_uros_ping_agent(timeout_ms, attempts);
    if (ret != RCL_RET_OK) return ret;

    rclc_support_init(&support, 0, NULL, &allocator);
    rclc_node_init_default(&node, "pico_node", "", &support);
    rclc_publisher_init_default(&temperature_publisher, &node, ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32), "temperature_publisher");
    rclc_publisher_init_default(&alive_publisher, &node, ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String), "alive_publisher");
    rclc_timer_init_default2(&timer, &support, RCL_MS_TO_NS(1000), temperature_timer_callback, true);
    rclc_timer_init_default2(&alive_timer, &support, RCL_MS_TO_NS(5000), alive_timer_callback, true);
    rclc_executor_init(&executor, &support.context, 3, &allocator);
    rclc_executor_add_timer(&executor, &timer);
    rclc_executor_add_timer(&executor, &alive_timer);
    rclc_executor_add_subscription(&executor, &status_led_subscriber, &status_led_msg, &status_led_callback, ON_NEW_DATA);

    gpio_put(LED_PIN, 1);

    msg.data = 0;

    while (true) rclc_executor_spin_some(&executor, RCL_MS_TO_NS(100));

    return 0;
}
