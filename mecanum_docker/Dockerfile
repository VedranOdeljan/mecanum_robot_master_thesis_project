FROM ros:humble-ros-core
#FROM dustynv/ros:humble-ros-base-l4t-r36.2.0

ENV DEBIAN_FRONTEND=noninteractive
    
RUN apt-get update && apt-get install -y \
    apt-utils \
    nano \
    build-essential \
    cmake \
    git \
    wget curl \
    gnupg2 \
    python3-colcon-common-extensions \
    python3-vcstool \
    ros-humble-xacro \
    ros-humble-robot-state-publisher \
    ros-humble-ros2-control \
    ros-humble-ros2-controllers \
    ros-humble-controller-manager \
    ros-humble-rmw-fastrtps-cpp \
    ros-humble-rmw-cyclonedds-cpp \
    ros-humble-joint-state-publisher-gui \
    ros-humble-rviz2 \
    ros-humble-joy \
    jstest-gtk \
    ros-humble-teleop-twist-joy \
    ros-humble-rqt \
    ros-humble-teleop-twist-keyboard \
    ros-humble-rqt-common-plugins \
    x11-apps \
    ros-humble-hardware-interface \
    ros-humble-controller-manager-msgs \
    ros-humble-ros2-control-test-assets \
    ros-humble-joint-state-broadcaster \
    libserial-dev \ 
    libudev-dev \
    libusb-1.0-0-dev \
    pkg-config \
    libgtk-3-dev \
    libglfw3-dev \
    libssl-dev \
    ros-humble-slam-toolbox \
    ros-humble-navigation2 \
    ros-humble-nav2-bringup \
    ros-humble-nav2-map-server \
    ros-humble-nav2-amcl \
    && rm -rf /var/lib/apt/lists/*




ARG USERNAME=ros
ARG USER_UID=1000
ARG USER_GID=$USER_UID

RUN groupadd --gid $USER_GID $USERNAME \
    && useradd --uid $USER_UID --gid $USER_GID -m $USERNAME \
    && apt-get update && apt-get install -y sudo \
    && echo "USERNAME ALL=(ALL) NOPASSWD:ALL" >> /etc/sudoers



RUN echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
RUN echo "source /mecanum_ws/install/setup.bash" >> ~/.bashrc
RUN echo "export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp" >> ~/.bashrc
RUN echo "export ROS_DOMAIN_ID=40" >> ~/.bashrc

ENV DISPLAY=:0 
ENV QT_X11_NO_MITSHM=1 

ENV RCUTILS_COLORIZED_OUTPUT=1
CMD ["bash"]
