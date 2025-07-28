/**
 * \file
 * \brief An example how you can write a custom node that runs the sensor filter chain and does some other tasks.
 * \author Martin Pecka
 * SPDX-License-Identifier: Unlicense
 * SPDX-FileCopyrightText: Czech Technical University in Prague
 */

#include <sensor_msgs/msg/point_cloud2.hpp>
#include <filter_chains_erdc/FilterChainNode.hpp>

class MyClass : public filter_chains_erdc::FilterChainNode<sensor_msgs::msg::PointCloud2>
{
  public: MyClass(rclcpp::Node::SharedPtr node) :
    filter_chains_erdc::FilterChainNode<sensor_msgs::msg::PointCloud2>("sensor_msgs::msg::PointCloud2", "my_filter_chain", node)
  {
    // Constructor of your class
  }
  
  protected: bool filter(const sensor_msgs::msg::PointCloud2& msgIn, sensor_msgs::msg::PointCloud2& msgOut) override
  {
    // your custom logic that is run before filtering each message
    return filter_chains_erdc::FilterChainNode<sensor_msgs::msg::PointCloud2>::filter(msgIn, msgOut);
  }

  // custom class code
};


int main(int argc, char** argv)
{
  ros::init(argc, argv, "my_filter_chain");
  ros::NodeHandle nh("~");
  MyClass node(nh);
  ros::spin();
}