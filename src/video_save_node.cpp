#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>

class ImageRecorderNode : public rclcpp::Node
{
public:
    ImageRecorderNode() : Node("image_recorder_node")
    {
        // 声明参数
        this->declare_parameter<std::string>("image_topic", "/image_raw");
        this->declare_parameter<std::string>("video_path", "/home/c/put.avi");

        // 获取参数
        std::string image_topic = this->get_parameter("image_topic").as_string();
        video_path_ = this->get_parameter("video_path").as_string();

        // 订阅图像话题
        image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
            image_topic, 10,
            std::bind(&ImageRecorderNode::image_callback, this, std::placeholders::_1));

        RCLCPP_INFO(this->get_logger(), "?? 订阅图像话题: %s", image_topic.c_str());
        RCLCPP_INFO(this->get_logger(), "?? 视频保存路径: %s", video_path_.c_str());
    }

    ~ImageRecorderNode()
    {
        if (video_writer_.isOpened())
        {
            video_writer_.release();
            RCLCPP_INFO(this->get_logger(), "? 视频保存完毕: %s", video_path_.c_str());
        }
        else
        {
            RCLCPP_WARN(this->get_logger(), "?? 视频保存失败（未写入或未初始化）");
        }
    }

private:
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
    cv::VideoWriter video_writer_;
    std::string video_path_;
    bool initialized_ = false;

    void image_callback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        cv::Mat frame;
        try
        {
            frame = cv_bridge::toCvCopy(msg, "bgr8")->image;
        }
        catch (cv_bridge::Exception &e)
        {
            RCLCPP_ERROR(this->get_logger(), "cv_bridge 错误: %s", e.what());
            return;
        }

        if (!initialized_)
        {
            if (frame.empty())
            {
                RCLCPP_WARN(this->get_logger(), "?? 首帧图像为空，跳过初始化");
                return;
            }

            int fps = 30;
            cv::Size size(frame.cols, frame.rows);

            // 尝试使用 XVID，如果失败你可以尝试 MP4V 或 MJPG
            video_writer_.open(video_path_, cv::VideoWriter::fourcc('X','V','I','D'), fps, size);

            if (!video_writer_.isOpened())
            {
                RCLCPP_ERROR(this->get_logger(), "? 无法打开视频文件: %s", video_path_.c_str());
                return;
            }

            initialized_ = true;
            RCLCPP_INFO(this->get_logger(), "?? 开始录制视频: 分辨率 %dx%d, FPS=%d", size.width, size.height, fps);
        }

        video_writer_.write(frame);
    }
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ImageRecorderNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
