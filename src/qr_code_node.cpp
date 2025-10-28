#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "geometry_msgs/msg/point.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "cv_bridge/cv_bridge.h"


class QRCodeScanner : public rclcpp::Node
{
public:
    QRCodeScanner() : Node("qr_code_scanner_node")
    {
        this->declare_parameter<bool>("show_debug_window", false);
        show_debug_window_ = this->get_parameter("show_debug_window").as_bool();
        
        this->declare_parameter<std::string>("image_topic", "/image");
        std::string topic = this->get_parameter("image_topic").as_string();
        // 创建 ROS 订阅者：订阅图像
        image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
            topic, 10,
            std::bind(&QRCodeScanner::image_callback, this, std::placeholders::_1));

        // 创建发布者
        url_pub = this->create_publisher<std_msgs::msg::String>("/qr_code/url", 10);
        center_pub = this->create_publisher<geometry_msgs::msg::Point>("/qr_code/center", 10);
        delta_pub = this->create_publisher<geometry_msgs::msg::Point>("/qr_code/delta", 10);
    }

private:
    bool show_debug_window_;
    
    void image_callback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        // ROS 图像 → OpenCV 图像
        cv::Mat frame;
        try
        {
            frame = cv_bridge::toCvCopy(msg, "bgr8")->image;
        }
        catch (cv_bridge::Exception &e)
        {
            RCLCPP_ERROR(this->get_logger(), "cv_bridge 转换失败: %s", e.what());
            return;
        }

        if (frame.empty())
            return;

        // 初始化图像中心
        int frameCenterX = frame.cols / 2;
        int frameCenterY = frame.rows / 2;

        std::vector<cv::Point> bbox;
        bool found = qrDetector.detect(frame, bbox);
        std::string data;

        if (found && bbox.size() == 4 && cv::contourArea(bbox) > 0.0) {
            data = qrDetector.decode(frame, bbox);
            if (!data.empty())
            {
                for (int i = 0; i < 4; ++i)
                {
                    cv::line(frame, bbox[i], bbox[(i + 1) % 4], cv::Scalar(0, 255, 0), 2);
                }

                int cx = 0, cy = 0;
                for (const auto &pt : bbox)
                {
                    cx += pt.x;
                    cy += pt.y;
                }
                cx /= 4;
                cy /= 4;

                int dx = cx - frameCenterX;
                int dy = cy - frameCenterY;

                cv::circle(frame, cv::Point(cx, cy), 5, cv::Scalar(0, 0, 255), -1);
                cv::circle(frame, cv::Point(frameCenterX, frameCenterY), 4, cv::Scalar(255, 0, 255), -1);

                std::string deltaText = "Delta: (" + std::to_string(dx) + ", " + std::to_string(dy) + ")";
                cv::putText(frame, deltaText, cv::Point(20, 40), cv::FONT_HERSHEY_SIMPLEX, 0.7, {255, 0, 0}, 2);

                // 发布消息
                std_msgs::msg::String url_msg;
                url_msg.data = data;
                url_pub->publish(url_msg);

                geometry_msgs::msg::Point center_msg;
                center_msg.x = cx;
                center_msg.y = cy;
                center_msg.z = 0.0;
                center_pub->publish(center_msg);

                geometry_msgs::msg::Point delta_msg;
                delta_msg.x = dx;
                delta_msg.y = dy;
                delta_msg.z = 0.0;
                delta_pub->publish(delta_msg);
            }
        }

        
        if (show_debug_window_) {
            cv::imshow("QR Code Detection", frame);
            cv::waitKey(1);
        }
    }

    // 成员变量
    cv::QRCodeDetector qrDetector;

    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr url_pub;
    rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr center_pub;
    rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr delta_pub;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<QRCodeScanner>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    cv::destroyAllWindows();
    return 0;
}
