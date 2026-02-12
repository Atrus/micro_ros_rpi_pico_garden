
#include <stdio.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/int32.h>
#include <rmw_microros/rmw_microros.h>

#include "pico/stdlib.h"
#include "pico_uart_transports.h" 

const uint LED_PIN = 25;



rcl_publisher_t publisher;
std_msgs__msg__Int32 msg;
int counter = 0;

rcl_publisher_t temperature_publisher;
std_msgs__msg__Int32 temperature_msg;

void timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
    msg.data = counter;
    rcl_publish(&publisher, &msg, NULL);
    counter++;
    if (counter % 5 == 0) {
        gpio_put(LED_PIN, !gpio_get(LED_PIN));
    }
}

// Callback to publish temperature
void temperature_timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
    // Generate a random value between 15.0 and 30.0 with one decimal
    float random = 15.0f + ((float)(rand() % 151) / 10.0f); // 15.0 to 30.0
    temperature_msg.data = random;
    rcl_publish(&temperature_publisher, &temperature_msg, NULL);
}

int main()
{
    rmw_uros_set_custom_transport(true, NULL, pico_serial_transport_open,
                                  pico_serial_transport_close, pico_serial_transport_write,
                                  pico_serial_transport_read);

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    rcl_timer_t timer;
    rcl_timer_t temperature_timer;
    rcl_node_t node;
    rcl_allocator_t allocator;
    rclc_support_t support;
    rclc_executor_t executor;

    allocator = rcl_get_default_allocator();

    // Wait for agent successful ping for 10 seconds.
    const int timeout_ms = 1000; 
    const uint8_t attempts = 10;

    rcl_ret_t ret = rmw_uros_ping_agent(timeout_ms, attempts);

    if (ret != RCL_RET_OK)
    {
        // Unreachable agent, exiting program.
        return ret;
    }

    rclc_support_init(&support, 0, NULL, &allocator);

    rclc_node_init_default(&node, "pico_G_node", "", &support);

    rclc_publisher_init_default(&publisher, &node,
                                ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32), "pico_G_counter");
    rclc_publisher_init_default(&temperature_publisher, &node,
                                ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32), "pico_G_temperature");



    // Timer for the counter (callback every 1000ms)
    rclc_timer_init_default(&timer, &support, RCL_MS_TO_NS(1000), timer_callback);
    // Timer for the temperature (callback every 1000ms)
    rclc_timer_init_default(&temperature_timer, &support, RCL_MS_TO_NS(1000), temperature_timer_callback);

    rclc_executor_init(&executor, &support.context, 2, &allocator);
    rclc_executor_add_timer(&executor, &timer);
    rclc_executor_add_timer(&executor, &temperature_timer);

    gpio_put(LED_PIN, 1);

    while (true) { rclc_executor_spin_some(&executor, RCL_MS_TO_NS(100)); }
    return 0;
}



