#include <rclcpp/rclcpp.hpp>

#include "vicarios_interfaces/srv/available_server_streams.hpp"
#include "vicarios_interfaces/srv/video_stream_enable.hpp"
#include "vicarios_interfaces/srv/point_cloud_stream_enable.hpp"
#include "vicarios_interfaces/srv/video_point_cloud_stream_enable.hpp"
#include "vicarios_interfaces/srv/stream_stop.hpp"
#include "vicarios_interfaces/msg/stop_stream_request.hpp"


#include <chrono>
#include <thread>
#include <iostream>
#include <string>

using namespace std::chrono_literals;

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("vicarios_streaming_client");

  auto available_client = node->create_client<vicarios_interfaces::srv::AvailableServerStreams>(
    "available_sensor_server");

  auto combined_enable_client = node->create_client<vicarios_interfaces::srv::VideoPointCloudStreamEnable>(
    "combined_stream_enable");

  auto video_enable_client = node->create_client<vicarios_interfaces::srv::VideoStreamEnable>(
    "video_stream_enable");

  auto pc_enable_client = node->create_client<vicarios_interfaces::srv::PointCloudStreamEnable>(
    "pointcloud_stream_enable");

  auto stop_client = node->create_client<vicarios_interfaces::srv::StreamStop>(
    "stream_stop");

 // after creating all the clients:
std::vector<rclcpp::ClientBase::SharedPtr> clients = {
  available_client,
  combined_enable_client,
  video_enable_client,
  pc_enable_client,
  stop_client
};

for (auto & c : clients) {
  while (!c->wait_for_service(std::chrono::seconds(1))) {
    if (!rclcpp::ok()) {
      RCLCPP_ERROR(node->get_logger(), "Interrupted while waiting for services.");
      return 1;
    }
    RCLCPP_INFO(node->get_logger(), "Waiting for service %s...", c->get_service_name());
  }
}
  rclcpp::Rate loop_rate(100);

  while (rclcpp::ok()) {
    // ----- Query available streams -----
    auto avail_req = std::make_shared<vicarios_interfaces::srv::AvailableServerStreams::Request>();
    avail_req->ip_address = "10.240.14.66";

    {
      auto future = available_client->async_send_request(avail_req);
      if (rclcpp::spin_until_future_complete(node, future) != rclcpp::FutureReturnCode::SUCCESS) {
        RCLCPP_ERROR(node->get_logger(), "Failed to call available stream service");
        return 1;
      }
      const auto resp = future.get();
      RCLCPP_INFO(node->get_logger(), "From client: Retrieving the available stream");
      if (!resp->available_streams.video_streams.empty()) {
        const auto & v = resp->available_streams.video_streams[0];
        RCLCPP_INFO(node->get_logger(), "Server says [%s]", v.id.c_str());
        RCLCPP_INFO(node->get_logger(), "Default bitrate:   [%d]", v.default_request.bitrate);
        RCLCPP_INFO(node->get_logger(), "Default quality:   [%d]", v.default_request.quality);
        RCLCPP_INFO(node->get_logger(), "Default framerate: [%d]", v.default_request.framerate);
        RCLCPP_INFO(node->get_logger(), "Default stereo:    [%d]", v.default_request.stereo_setting);
      } else {
        RCLCPP_WARN(node->get_logger(), "No video_streams reported.");
      }
    }

    std::cout << "Sleeping for 1 secs..." << std::endl;
    std::this_thread::sleep_for(1s);

    // ----- Loop: start combined stream → wait → stop → wait -----
    while (rclcpp::ok()) {
      std::cout << "Sleeping for 2 secs..." << std::endl;
      std::this_thread::sleep_for(2s);

      // Build combined request
      auto combined_req = std::make_shared<vicarios_interfaces::srv::VideoPointCloudStreamEnable::Request>();
      combined_req->video_pc_combined_stream_req.id            = "RS_1";
      combined_req->video_pc_combined_stream_req.pc_type       = 2; // (XYZRGB?) keep numeric to match your enums
      combined_req->video_pc_combined_stream_req.bitrate       = 1;
      combined_req->video_pc_combined_stream_req.quality       = 3;
      combined_req->video_pc_combined_stream_req.framerate     = 15;
      combined_req->video_pc_combined_stream_req.stereo_setting= 1;
      combined_req->video_pc_combined_stream_req.max_depth     = 2.0;

      RCLCPP_INFO(node->get_logger(), "Starting combined stream for %s",
                  combined_req->video_pc_combined_stream_req.id.c_str());

      {
        auto future = combined_enable_client->async_send_request(combined_req);
        if (rclcpp::spin_until_future_complete(node, future) != rclcpp::FutureReturnCode::SUCCESS) {
          RCLCPP_ERROR(node->get_logger(), "Failed to call combined stream for %s",
                       combined_req->video_pc_combined_stream_req.id.c_str());
          return 1;
        }
        const auto resp = future.get();
        RCLCPP_INFO(node->get_logger(), "Server says [ID: %s]", resp->response.id.c_str());
        RCLCPP_INFO(node->get_logger(), "Server says [Video port: %s]", resp->response.port_video.c_str());
        RCLCPP_INFO(node->get_logger(), "Server says [PCL port: %s]", resp->response.port_point_cloud.c_str());
        RCLCPP_INFO(node->get_logger(), "Server says [Info: %s]", resp->response.info.c_str());
        RCLCPP_INFO(node->get_logger(), "Server says [Stream type: %d]", resp->response.stream_type);
      }

      std::cout << "Sleeping for 30 secs..." << std::endl;
      std::this_thread::sleep_for(30s);

      // Stop the stream
      auto stop_req = std::make_shared<vicarios_interfaces::srv::StreamStop::Request>();
      stop_req->stop_request.id = "RS_1";
      // Prefer the enum constant if available; otherwise keep the numeric value you used before.
      stop_req->stop_request.stream_type =
        vicarios_interfaces::msg::StopStreamRequest::VIDEO_AND_POINTCLOUD;

      {
        auto future = stop_client->async_send_request(stop_req);
        if (rclcpp::spin_until_future_complete(node, future) != rclcpp::FutureReturnCode::SUCCESS) {
          RCLCPP_ERROR(node->get_logger(),
                       "Failed to call stream stop service type=%d for %s",
                       stop_req->stop_request.stream_type, stop_req->stop_request.id.c_str());
          return 1;
        }
        RCLCPP_INFO(node->get_logger(),
                    "From client: stop stream type=%d for %s",
                    stop_req->stop_request.stream_type, stop_req->stop_request.id.c_str());
      }

      std::cout << "Sleeping for 30 secs..." << std::endl;
      std::this_thread::sleep_for(30s);
    }

    rclcpp::spin_some(node);
    loop_rate.sleep();
  }

  rclcpp::shutdown();
  return 0;
}