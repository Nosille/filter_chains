#pragma once
/*
 * Copyright (c) 2021, Czech Technical University in Prague
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the Willow Garage, Inc. nor the names of its
 *       contributors may be used to endorse or promote products derived from
 *       this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <rclcpp/rclcpp.hpp>
#include <image_transport/image_transport.hpp>
#include <filter_msgs_erdc/msg/image_and_info.hpp>

#include <rosidl_typesupport_introspection_cpp/identifier.hpp>
#include <rosidl_typesupport_introspection_cpp/message_introspection.hpp>

#include "filters/filter_chain.hpp"

using namespace std::chrono_literals;

namespace filter_chains_erdc
{

template <typename T>
class FilterChainBase
{
  protected:
    typename rclcpp::Subscription<T>::SharedPtr m_inputSubscriber;
    typename rclcpp::Publisher<T>::SharedPtr m_outputPublisher;

    std::string m_dataType;
    typename filters::FilterChain<T> m_filterChain;
    T msg;


  public: 
    FilterChainBase(std::string data_type)
    : m_filterChain(data_type)
    {
      m_dataType = data_type;
    }

    virtual ~FilterChainBase() = default;

  protected: 
    virtual void configure(const std::string& filterChainNamespace, rclcpp::Node::SharedPtr node, const rmw_qos_profile_t qos)
    {
           
      // Configure filter chain
      RCLCPP_INFO_STREAM(node->get_logger(), "Configuring filter chain of type " << m_dataType <<
        " from namespace " << node->get_namespace() << "/" << filterChainNamespace);      
      if (!m_filterChain.configure(filterChainNamespace, node))
      {
        RCLCPP_ERROR_STREAM(node->get_logger(), "Configuration of filter chain for "
          << m_dataType << " is invalid, the chain will not be run.");
        throw std::runtime_error("Filter configuration error");
      }

      RCLCPP_INFO_STREAM(node->get_logger(), "Configured filter chain of type " << m_dataType <<
        " from namespace " << node->get_namespace() << "/" << filterChainNamespace);

      // Create Subscriber and Publisher
      rclcpp::QoS qos_from_rmw(rclcpp::QoSInitialization::from_rmw(qos), qos);      
      m_inputSubscriber = node->create_subscription<T>("input", qos_from_rmw, std::bind(&FilterChainBase::subscriberCallback, this, std::placeholders::_1));
      m_outputPublisher = node->create_publisher<T>("output", qos_from_rmw);
      
      RCLCPP_INFO_STREAM(node->get_logger(), "Finished Configuring");
    }

    virtual void subscriberCallback(const typename T::ConstPtr& msgIn)
    {
      typename T::Ptr msgOut(new T);
      if (this->filter(*msgIn, *msgOut))
        this->m_outputPublisher->publish(*msgOut);
    }

    virtual bool filter(const T& msgIn, T& msgOut)
    {
      if (!this->m_filterChain.update(msgIn, msgOut))
      {
        auto & clk = *m_filterChain.get_node()->get_clock();
        RCLCPP_ERROR_THROTTLE(m_filterChain.get_node()->get_logger(), clk, 1000, "Filtering data from time %i.%i failed.",
          msgIn.header.stamp.sec, msgIn.header.stamp.sec);
        return false;
      }

      return true;
    }
};

template<>
class FilterChainBase <filter_msgs_erdc::msg::ImageAndInfo>
{
  protected: 
    // std::shared_ptr<image_transport::ImageTransport> m_it;
    image_transport::CameraSubscriber m_inputSubscriber;
    image_transport::CameraPublisher m_outputPublisher;

    std::string m_dataType;
    filters::FilterChain<filter_msgs_erdc::msg::ImageAndInfo> m_filterChain;
    filter_msgs_erdc::msg::ImageAndInfo msg;


  public: 
    FilterChainBase(std::string data_type)
    : m_filterChain(data_type)
    {
      m_dataType = data_type;
    }

    virtual ~FilterChainBase() = default;

  protected: 
    virtual void configure(const std::string& filterChainNamespace, rclcpp::Node::SharedPtr node, const rmw_qos_profile_t qos)
    {
      // Configure filter chain
      if (!m_filterChain.configure(filterChainNamespace, node))
      {
        RCLCPP_ERROR_STREAM(node->get_logger(), "Configuration of filter chain for "
          << m_dataType << " is invalid, the chain will not be run.");
        throw std::runtime_error("Filter configuration error");
      }

      RCLCPP_INFO_STREAM(node->get_logger(), "Configured filter chain of type " << m_dataType <<
        " from namespace " << node->get_namespace() << "/" << filterChainNamespace);

      // m_it.reset(new image_transport::ImageTransport(node));
      m_outputPublisher = image_transport::create_camera_publisher(node.get(), "output/image", qos);
      m_inputSubscriber = image_transport::create_camera_subscription(node.get(), "input", std::bind(&FilterChainBase::callbackShared, this, std::placeholders::_1, std::placeholders::_2), "raw", qos);
    }

    virtual void callbackShared(const sensor_msgs::msg::Image::ConstPtr& imageIn, const sensor_msgs::msg::CameraInfo::ConstPtr& infoIn)
    {
      filter_msgs_erdc::msg::ImageAndInfo::Ptr msgIn(new filter_msgs_erdc::msg::ImageAndInfo);
      msgIn->header = imageIn->header;
      msgIn->image = *imageIn;
      msgIn->info = *infoIn;
      filter_msgs_erdc::msg::ImageAndInfo::Ptr msgOut(new filter_msgs_erdc::msg::ImageAndInfo);
      if (this->filter(*msgIn, *msgOut))
        m_outputPublisher.publish(msgOut->image, msgOut->info);
    }

    // virtual void callbackReference(const sensor_msgs::Image& imageIn, const sensor_msgs::CameraInfo& infoIn)
    // {
    //   sensor_msgs::Image image(imageIn);
    //   sensor_msgs::CameraInfo info(infoIn);
    //   filter_msgs_erdc::msg::ImageAndInfo msgIn;
    //   msgIn.image = image;
    //   msgIn.info = info;
    //   if (this->filter(msgIn, this->msg))
    //     this->outputPublisher.publish(this->msg.image, this->msg.info);
    // }

    virtual bool filter(const filter_msgs_erdc::msg::ImageAndInfo& msgIn, filter_msgs_erdc::msg::ImageAndInfo& msgOut)
    {
      RCLCPP_INFO_STREAM(this->m_filterChain.get_node()->get_logger(), "Filter");
      if (!this->m_filterChain.update(msgIn, msgOut))
      {
        auto & clk = *m_filterChain.get_node()->get_clock();
        RCLCPP_ERROR_THROTTLE(m_filterChain.get_node()->get_logger(), clk, 1000, "Filtering data from time %i.%i failed.",
          msgIn.header.stamp.sec, msgIn.header.stamp.sec);
        return false;
      }

      return true;
    }

};

}