#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>

class VideoSubscriber : public rclcpp::Node {
public:
    VideoSubscriber() : Node("video_subscriber") {
        // 创建订阅者
        subscription_ = this->create_subscription<sensor_msgs::msg::Image>(
            "video_frames", 
            10,
            std::bind(&VideoSubscriber::image_callback, this, std::placeholders::_1));
        
        // 创建窗口
        cv::namedWindow("Received Video", cv::WINDOW_AUTOSIZE);
        
        RCLCPP_INFO(this->get_logger(), "Video subscriber started, waiting for frames...");
    }
    
    ~VideoSubscriber() {
        // 关闭窗口
        cv::destroyAllWindows();
    }

private:
    void image_callback(const sensor_msgs::msg::Image::SharedPtr msg) {
        try {
            // 将ROS 2消息转换为OpenCV图像
            cv_bridge::CvImagePtr cv_ptr = cv_bridge::toCvCopy(msg, "bgr8");
            cv::Mat frame = cv_ptr->image;
            
            // 在图像上添加接收信息
            cv::putText(frame, 
                       "ROS 2 Video Transfer", 
                       cv::Point(10, 30), 
                       cv::FONT_HERSHEY_SIMPLEX, 
                       0.7, 
                       cv::Scalar(0, 255, 255), 
                       2);
            
            cv::putText(frame, 
                       "Press 'q' to quit", 
                       cv::Point(10, 60), 
                       cv::FONT_HERSHEY_SIMPLEX, 
                       0.5, 
                       cv::Scalar(255, 255, 255), 
                       1);
            
            // 显示图像
            cv::imshow("Received Video", frame);
            
            // 检查按键输入
            int key = cv::waitKey(1);
            if (key == 'q' || key == 'Q') {
                RCLCPP_INFO(this->get_logger(), "User requested quit");
                rclcpp::shutdown();
            }
            
        } catch (const cv_bridge::Exception& e) {
            RCLCPP_ERROR(this->get_logger(), "Image conversion error: %s", e.what());
        }
    }
    
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
};

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<VideoSubscriber>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
