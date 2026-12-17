#pragma once
#include "socketcan_interface_msgs/msg/socketcan.hpp"

#include <rclcpp/rclcpp.hpp>
#include <vector>
#include <net/if.h>
#include <sys/socket.h>

#include <linux/can.h>

namespace socketcan
{
class SocketcanInterface : public rclcpp::Node
{
private:
    rclcpp::Publisher<socketcan_interface_msgs::msg::Socketcan>::SharedPtr pub_;
    rclcpp::Subscription<socketcan_interface_msgs::msg::Socketcan>::SharedPtr _subscription;
    rclcpp::TimerBase::SharedPtr _pub_timer;

    rclcpp::QoS _qos = rclcpp::QoS(40).keep_all();

    void _publisher_callback();
    void _subscriber_callback(const socketcan_interface_msgs::msg::Socketcan::SharedPtr msg);

    int64_t interval_ms = 2;
    
    int s;
    struct sockaddr_can addr;
    struct ifreq ifr;
public:
    SocketcanInterface();
};
} // namespace socketcan
