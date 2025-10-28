from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument('show_debug_window', default_value='true'),
        DeclareLaunchArgument('enable_trackbars', default_value='true'),
        DeclareLaunchArgument('image_topic', default_value='/image'),

        Node(
            package='your_pkg_name',
            executable='color_tracker_node',
            name='color_tracker_node',
            parameters=[{
                'show_debug_window': LaunchConfiguration('show_debug_window'),
                'enable_trackbars': LaunchConfiguration('enable_trackbars'),
                'image_topic': LaunchConfiguration('image_topic')
            }]
        )
    ])
