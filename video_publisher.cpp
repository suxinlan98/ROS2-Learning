#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <chrono>

using namespace std::chrono_literals;

class VideoPublisher : public rclcpp::Node {
public:
    VideoPublisher() : Node("video_publisher") {
        // 声明参数
        this->declare_parameter("video_path", "/home/suxinlan/code/opencv/Resources/video.mp4");
        this->declare_parameter("publish_rate", 30.0);
        
        // 获取参数
        std::string video_path = this->get_parameter("video_path").as_string();
        double publish_rate = this->get_parameter("publish_rate").as_double();
        
        // 打开视频文件
        cap.open(video_path);
        if (!cap.isOpened()) {
            RCLCPP_ERROR(this->get_logger(), "Cannot open video file: %s", video_path.c_str());
            RCLCPP_ERROR(this->get_logger(), "Please make sure the video file exists");
            return;
        }
        
        // 获取视频信息
        double video_fps = cap.get(cv::CAP_PROP_FPS);
        int video_width = cap.get(cv::CAP_PROP_FRAME_WIDTH);
        int video_height = cap.get(cv::CAP_PROP_FRAME_HEIGHT);
        
        RCLCPP_INFO(this->get_logger(), "Video info: %dx%d, %.1f FPS", 
                   video_width, video_height, video_fps);
        
        // 创建发布者
        publisher_ = this->create_publisher<sensor_msgs::msg::Image>("video_frames", 10);
        
        // 设置发布频率
        double actual_rate = (publish_rate > 0) ? publish_rate : video_fps;
        auto timer_period = std::chrono::milliseconds(static_cast<int>(1000.0 / actual_rate));
        
        // 创建定时器发布视频帧
        timer_ = this->create_wall_timer(
            timer_period,
            std::bind(&VideoPublisher::timer_callback, this));
            
        RCLCPP_INFO(this->get_logger(), "Video publisher started, rate: %.1f Hz", actual_rate);
    }

private:
    void timer_callback() {
        cv::Mat frame;
        cap >> frame;  // 读取一帧
        
        // 如果视频结束，重新开始
        if (frame.empty()) {
            cap.set(cv::CAP_PROP_POS_FRAMES, 0);
            RCLCPP_INFO(this->get_logger(), "Video ended, restarting");
            return;
        }
        
        try {
            // 将OpenCV图像转换为ROS 2消息
            auto msg = cv_bridge::CvImage(
                std_msgs::msg::Header(), 
                "bgr8", 
                frame
            ).toImageMsg();
            
            // 设置时间戳
            msg->header.stamp = this->now();
            msg->header.frame_id = "video_frame";
            
            // 发布消息
            publisher_->publish(*msg);
            
        } catch (const cv_bridge::Exception& e) {
            RCLCPP_ERROR(this->get_logger(), "Image conversion error: %s", e.what());
        }
    }
    
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    cv::VideoCapture cap;
};

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<VideoPublisher>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
