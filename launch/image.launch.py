from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration

def generate_launch_description():
    return LaunchDescription([
        # 声明可配置参数
        DeclareLaunchArgument(
            'camera_device',
            default_value='/dev/usb_camera',
            description='Camera device path (e.g. /dev/video0)'
        ),
        DeclareLaunchArgument(
            'image_topic',
            default_value='/image',
            description='ROS topic to publish image messages'
        ),

        # 启动 C++ 可执行程序
        Node(
            package='opencv_cpp',  # TODO: 替换为你的功能包名
            executable='image_publisher_node',  # TODO: 替换为你的 C++ 可执行文件名
            name='image_publisher_node',
            parameters=[{
                'camera_device': LaunchConfiguration('camera_device'),
                'image_topic': LaunchConfiguration('image_topic'),
            }],
            output='screen'
        )
    ])
