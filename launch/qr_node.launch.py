from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument(
            'image_topic',
            default_value='/image',
            description='Image topic to subscribe to'
        ),
        DeclareLaunchArgument(
            'show_debug_window',
            default_value='false',
            description='Whether to show OpenCV debug window'
        ),

        Node(
            package='opencv_cpp',
            executable='qr_code_node',
            name='qr_code_scanner',
            parameters=[{
                'image_topic': LaunchConfiguration('image_topic'),
                'show_debug_window': LaunchConfiguration('show_debug_window'),
            }]
        ),
    ])
