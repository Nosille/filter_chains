#include <optional>

#include <rclcpp/rclcpp.hpp>
#include "builtin_interfaces/msg/time.hpp"

#include <std_msgs/msg/header.hpp>
#include <pluginlib/class_list_macros.hpp>

#include <filters/filter_chain.hpp>

#include "include_all_msgs.hpp"

namespace filter_chains
{

template<typename T>
class ChangeHeader : public filters::FilterBase<T>
{

  protected: bool configure() override
  {
    RCLCPP_INFO_STREAM(this->logging_interface_->get_logger(), "ChangeHeaderFilter started");

    {
      std::string frameIdParam; 
      if (this->getParam("frame_id_prefix", frameIdParam)
          && frameIdParam != "")
      {
        RCLCPP_INFO_STREAM(this->logging_interface_->get_logger(), "  frame_id_prefix: " << frameIdParam);        
        this->newFrameIdPrefix = frameIdParam;
      }

      if (this->getParam("frame_id_suffix", frameIdParam)
          && frameIdParam != "")
      {
        RCLCPP_INFO_STREAM(this->logging_interface_->get_logger(), "  frame_id_suffix: " << frameIdParam);        
        this->newFrameIdSuffix = frameIdParam;
      }

      if (this->getParam("frame_id", frameIdParam)
          && frameIdParam != "")
      {
        RCLCPP_INFO_STREAM(this->logging_interface_->get_logger(), "  frame_id: " << frameIdParam);        
        this->newFrameId = frameIdParam;
      }
    }

    {
      double stampParam;
      if (this->getParam("stamp_relative", stampParam)
          && abs(stampParam) >= 0.001)
      {
          RCLCPP_INFO_STREAM(this->logging_interface_->get_logger(), "  stamp_relative: " << stampParam);  
          builtin_interfaces::msg::Duration stampRel;
          stampRel.sec = static_cast<int32_t>(stampParam);
          stampRel.nanosec = static_cast<uint32_t>((stampParam - stampRel.sec) * 1e9);
          this->newStampRel = stampRel;
      }  
      if (this->getParam("stamp", stampParam)
          && abs(stampParam) >= 0.001)      
      {
          RCLCPP_INFO_STREAM(this->logging_interface_->get_logger(), "  stamp: " << stampParam);  
          builtin_interfaces::msg::Time stamp;
          stamp.sec = static_cast<int32_t>(stampParam);
          stamp.nanosec = static_cast<uint32_t>((stampParam - stamp.sec) * 1e9);
          this->newStampAbs = stamp;
      }
    }

    return true;
  }

  public: bool update(const T& data_in, T& data_out) override
  {
    data_out = data_in;

    if (this->newFrameIdPrefix.has_value())
      data_out.header.frame_id = this->newFrameIdPrefix.value() + data_out.header.frame_id;

    if (this->newFrameIdSuffix.has_value())
      data_out.header.frame_id += this->newFrameIdSuffix.value();

    if (this->newFrameId.has_value())
      data_out.header.frame_id = this->newFrameId.value();

    if (this->newStampRel.has_value())
    {
      rclcpp::Time time_point(data_out.header.stamp); // Convert builtin_interfaces::msg::Time to rclcpp::Time
      rclcpp::Duration duration_value(this->newStampRel.value()); // Convert builtin_interfaces::msg::Duration to rclcpp::Duration

      rclcpp::Time new_time_point = time_point + duration_value;

      data_out.header.stamp = new_time_point;
    }
    if (this->newStampAbs.has_value())
      data_out.header.stamp = this->newStampAbs.value();


    return true;
  }

  private: std::optional<std::string> newFrameId;
  private: std::optional<std::string> newFrameIdPrefix;
  private: std::optional<std::string> newFrameIdSuffix;

  private: std::optional<builtin_interfaces::msg::Time> newStampAbs;
  private: std::optional<builtin_interfaces::msg::Duration> newStampRel;

};

}

REGISTER_ALL_MSG_FILTER(filter_chains::ChangeHeader)