#include "socketcan_interface/socketcan_interface_node.hpp"
#include "socketcan_interface_msgs/msg/socketcan.hpp"
#include <rclcpp/rclcpp.hpp>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <linux/can.h>
#include <cerrno>
#include <fcntl.h>
#include <cstdio>
#include <boost/format.hpp>

namespace socketcan
{
SocketcanInterface::SocketcanInterface() : rclcpp::Node("socketcan")
{
     using namespace std::chrono_literals;

    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
            perror("Socket");
            RCLCPP_ERROR(this->get_logger(), "Socket error");
    }

    strcpy(ifr.ifr_name, "can0" );
    ioctl(s, SIOCGIFINDEX, &ifr);

    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(s, (struct sockaddr *) &addr, sizeof(addr)) < 0) {
        perror("Bind");
        RCLCPP_ERROR(this->get_logger(), "Bind error");
    }

    if (fcntl(s, F_SETFL, O_NONBLOCK) < 0) {    //Set can socket to non-blocking mode.
        perror("Setting");
        RCLCPP_ERROR(this->get_logger(), "Can setting error");
    }


    _pub_timer = this->create_wall_timer(
        std::chrono::milliseconds(interval_ms),
        [this] { _publisher_callback(); }
    );

    pub_ = this->create_publisher<socketcan_interface_msgs::msg::Socketcan>(
        "can_rx",
        10
    );

    _subscription = this->create_subscription<socketcan_interface_msgs::msg::Socketcan>(
        "can_tx",
        _qos ,
        std::bind(&SocketcanInterface::_subscriber_callback, this, std::placeholders::_1)
    );
}

void SocketcanInterface::_publisher_callback()
{
    auto msg = std::make_shared<socketcan_interface_msgs::msg::Socketcan>();
    struct can_frame frame;
    int nbytes;

    while (true) {
        nbytes = read(s, &frame, sizeof(struct can_frame));
        if (nbytes < 0) {
            if (errno !=
                (EAGAIN | EWOULDBLOCK)) {   // these errors occur when nothing can be read in non-blocking mode.
                RCLCPP_ERROR(this->get_logger(), "Unexpected read error.");
            }
            break;
        }
        // RCLCPP_INFO(this->get_logger(), "Published ID:0x%x [%d] ", frame.can_id, frame.can_dlc);
        msg->header.stamp = this->now();
        msg->canid = frame.can_id;
        msg->candlc = frame.can_dlc;
        for (int i = 0; i < frame.can_dlc; i++) {
            msg->candata[i] = frame.data[i];
        }

        // RCLCPP_INFO(this->get_logger(), "can_id : %x, candlc : %d, candata : %x",msg->canid, msg->candlc, msg->candata[5]);

        pub_->publish(*msg);
    }
}

void SocketcanInterface::_subscriber_callback(const socketcan_interface_msgs::msg::Socketcan::SharedPtr msg)
{
    struct can_frame frame;

    frame.can_id = msg->canid;
// if (msg->canid > 0x7FF) {  // 拡張IDならフラグ付加
    frame.can_id |= CAN_EFF_FLAG;
// }

    if ((msg->candlc > 0) and (msg->candlc <= 8)) {
            frame.len = msg->candlc;
    } else {
            frame.len = 8;
    }
    std::string can_data_print;
    for (int i = 0; i < frame.len; ++i) {
        frame.data[i] = msg->candata[i];

        char str[64];
        sprintf(str, "0x%02X, ", msg->candata[i]);
        can_data_print = can_data_print + str;
    }
    // RCLCPP_INFO(this->get_logger(), "Sending ID: 0x%x, can data: %s", msg->canid, can_data_print.c_str());

    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
        perror("Write frame0");
        RCLCPP_ERROR(this->get_logger(), "Write error");
    }

}
}