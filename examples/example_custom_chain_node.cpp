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
    filter_chains_erdc::FilterChainNode<sensor_msgs::msg::PointCloud2>("sensor_msgs::msg::PointCloud2", node, "my_filter_chain")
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
  rclcpp::init(argc, argv);

  auto node = rclcpp::Node::make_shared<MyClass>("my_node");
  rclcpp::spin(node);
  rclcpp::shutdown();
  
  return 0;
}