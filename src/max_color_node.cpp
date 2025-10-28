#include <opencv2/opencv.hpp>
#include <iostream>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "geometry_msgs/msg/point.hpp"
#include "cv_bridge/cv_bridge.h"

class ColorTracker : public rclcpp::Node {
public:
    ColorTracker() : Node("color_tracker_node")
    {
        // 声明并读取参数
        this->declare_parameter<bool>("show_debug_window", false);
        this->declare_parameter<bool>("enable_trackbars", false);
        this->declare_parameter<std::string>("image_topic", "/image");

        show_debug_window_ = this->get_parameter("show_debug_window").as_bool();
        enable_trackbars_ = this->get_parameter("enable_trackbars").as_bool();
        std::string image_topic = this->get_parameter("image_topic").as_string();

        if (enable_trackbars_) {
            cv::namedWindow("Trackbars", cv::WINDOW_AUTOSIZE);
            cv::createTrackbar("Lower H", "Trackbars", &lowerH, 179);
            cv::createTrackbar("Lower S", "Trackbars", &lowerS, 255);
            cv::createTrackbar("Lower V", "Trackbars", &lowerV, 255);
            cv::createTrackbar("Upper H", "Trackbars", &upperH, 179);
            cv::createTrackbar("Upper S", "Trackbars", &upperS, 255);
            cv::createTrackbar("Upper V", "Trackbars", &upperV, 255);
        }

        // 订阅图像
        image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
            image_topic, 10, std::bind(&ColorTracker::imageCallback, this, std::placeholders::_1));

        center_pub_ = this->create_publisher<geometry_msgs::msg::Point>("max_color_center", 10);
        delta_pub_ = this->create_publisher<geometry_msgs::msg::Point>("center_delta", 10);
    }

private:
    void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        cv::Mat frame;
        try {
            frame = cv_bridge::toCvCopy(msg, "bgr8")->image;
        } catch (cv_bridge::Exception &e) {
            RCLCPP_ERROR(this->get_logger(), "cv_bridge 错误: %s", e.what());
            return;
        }

        if (frame.empty()) return;

        if (imageCenter_.x == 0 && imageCenter_.y == 0) {
            imageCenter_ = cv::Point(frame.cols / 2, frame.rows / 2);
        }

        cv::cvtColor(frame, hsv_, cv::COLOR_BGR2HSV);
        cv::Scalar lower(lowerH, lowerS, lowerV);
        cv::Scalar upper(upperH, upperS, upperV);
        cv::inRange(hsv_, lower, upper, mask_);
        cv::bitwise_and(frame, frame, result_, mask_);

        contours_.clear();
        cv::findContours(mask_, contours_, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

        maxArea_ = 0;
        maxContour_.clear();
        for (const auto &contour : contours_) {
            double area = cv::contourArea(contour);
            if (area > 500 && area > maxArea_) {
                maxArea_ = area;
                maxContour_ = contour;
            }
        }

        if (!maxContour_.empty()) {
            cv::Moments M = cv::moments(maxContour_);
            if (M.m00 != 0) {
                int cx = static_cast<int>(M.m10 / M.m00);
                int cy = static_cast<int>(M.m01 / M.m00);
                int dx = cx - imageCenter_.x;
                int dy = cy - imageCenter_.y;

                geometry_msgs::msg::Point center_msg, delta_msg;
                center_msg.x = cx; center_msg.y = cy; center_msg.z = 0.0;
                delta_msg.x = dx; delta_msg.y = dy; delta_msg.z = 0.0;

                center_pub_->publish(center_msg);
                delta_pub_->publish(delta_msg);

                if (show_debug_window_) {
                    cv::drawContours(frame, std::vector<std::vector<cv::Point>>{maxContour_}, -1, {0, 255, 0}, 2);
                    cv::circle(frame, cv::Point(cx, cy), 5, {0, 0, 255}, -1);
                    cv::circle(frame, imageCenter_, 5, {255, 0, 255}, -1);
                    std::string txt = "Delta: (" + std::to_string(dx) + ", " + std::to_string(dy) + ")";
                    cv::putText(frame, txt, cv::Point(20, 40), cv::FONT_HERSHEY_SIMPLEX, 0.7, {255, 0, 0}, 2);

                    cv::imshow("Frame", frame);
                    cv::imshow("Mask", mask_);
                    cv::imshow("Result", result_);
                    cv::waitKey(1);
                }
            }
        }
    }

    // 参数
    bool show_debug_window_, enable_trackbars_;
    int lowerH = 0, lowerS = 0, lowerV = 0;
    int upperH = 179, upperS = 255, upperV = 255;
    cv::Point imageCenter_;

    // 图像处理
    cv::Mat hsv_, mask_, result_;
    std::vector<std::vector<cv::Point>> contours_;
    std::vector<cv::Point> maxContour_;
    double maxArea_ = 0;

    // ROS
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
    rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr center_pub_, delta_pub_;
};

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ColorTracker>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    cv::destroyAllWindows();
    return 0;
}
