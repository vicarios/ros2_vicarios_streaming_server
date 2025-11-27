
#include "rclcpp/rclcpp.hpp"
#include <iostream>
#include <string>
#include <thread>
#include "vicarios_interfaces/srv/available_server_streams.hpp"
#include "vicarios_interfaces/srv/audio_stream_enable.hpp"
#include "vicarios_interfaces/srv/video_stream_enable.hpp"
#include "vicarios_interfaces/srv/point_cloud_stream_enable.hpp"
#include "vicarios_interfaces/srv/video_point_cloud_stream_enable.hpp"
#include "vicarios_interfaces/srv/stream_stop.hpp"
#include "vicarios_streaming_server/VicariosStreamingServer.h"
#include "vicarios_streaming_server/Settings.h"

#include "vicarios_streaming_server/VicariosSensors.h"
#include "vicarios_streaming_server/Param.h"
#include "vicarios_streaming_server/Streamer.h"



// Replace this with the real message type of your topic
//#include "vicarios_interfaces/msg/point_cloud_filter.hpp"

using namespace std;


class StreamingNode : public rclcpp::Node
{
  public:
    StreamingNode() : Node("vicario_streaming_server"), count_(0)
    {
      RCLCPP_INFO(this->get_logger(), "Hello from vicario_streaming_server_Node"); 
      timer_ = this->create_wall_timer(500ms, std::bind(&StreamingNode::timer_callback, this));
      
	  VicariosServer->UpdateAvailableSensors();

	  srv_available_ = create_service<vicarios_interfaces::srv::AvailableServerStreams>("available_sensor_server",
  		std::bind(&StreamingNode::RetrieveAvailableStreams, this, std::placeholders::_1, std::placeholders::_2));

	  srv_video_ = create_service<vicarios_interfaces::srv::VideoStreamEnable>("video_stream_enable", 
		std::bind(&StreamingNode::StartVideoStream, this, std::placeholders::_1, std::placeholders::_2));

	  srv_pcl_ = create_service<vicarios_interfaces::srv::PointCloudStreamEnable>("pointcloud_stream_enable", 
		std::bind(&StreamingNode::StartPointCloudStream, this, std::placeholders::_1, std::placeholders::_2));
	  
	  srv_combined_ = create_service<vicarios_interfaces::srv::VideoPointCloudStreamEnable>("combined_stream_enable", 
		std::bind(&StreamingNode::StartCombinedStream, this, std::placeholders::_1, std::placeholders::_2));
      
    }
    

  private:
    void timer_callback()
    {
      RCLCPP_INFO(this->get_logger(), "vicario_streaming_server_Node");
    }

	void RetrieveAvailableStreams(const std::shared_ptr<vicarios_interfaces::srv::AvailableServerStreams::Request> req, std::shared_ptr<vicarios_interfaces::srv::AvailableServerStreams::Response> res)
	{
			std::string client_ip = req->ip_address;
			RCLCPP_INFO(this->get_logger(),"Available Streams Information Request from client IP: %s",client_ip.c_str());

			if (!VicariosServer) {
					RCLCPP_ERROR(this->get_logger(), "VicariosServer is not valid! Failure.");
					res->available_streams.info = "VicariosServer is not valid";
				return;}

			std::vector<SensorInfo> sensor_info_vector;
			VicariosServer->GetSensorInfoVector(sensor_info_vector);
			RCLCPP_INFO(this->get_logger(), "\tFilling stream description data structures...");
			
			using vicarios_interfaces::msg::AudioStreamDescription;
			using vicarios_interfaces::msg::VideoStreamDescription;
			using vicarios_interfaces::msg::PointCloudStreamDescription;
			using vicarios_interfaces::msg::VideoPointCloudCombinedDescription;

			using vicarios_interfaces::msg::VideoStreamRequest;
			using vicarios_interfaces::msg::PointCloudStreamRequest;
			using vicarios_interfaces::msg::VideoPointCloudCombinedRequest;


				// iterate all known sensors
			for (SensorInfo & sensor : sensor_info_vector) {
				if (!sensor.status) {
					continue;  // skip unavailable sensors
				}

				// Microphone case
				if (sensor.name == "MICROPHONE") {
					AudioStreamDescription audio_desc;
					audio_desc.id = sensor.name;
					audio_desc.sample_rate = 48000;
					audio_desc.codec_info = AudioStreamDescription::LIBOPUS;
					res->available_streams.audio_streams.push_back(audio_desc);
					continue;
				}

			// Prepare descriptions
			VideoStreamDescription video_desc;
			PointCloudStreamDescription pc_desc;
			VideoPointCloudCombinedDescription combined_desc;

			// Initialize default video request
			video_desc.id = sensor.name;
			video_desc.default_request.id = sensor.name;
			video_desc.default_request.bitrate = VideoStreamRequest::LOW;
			video_desc.default_request.quality = VideoStreamRequest::HIGH;

			if (!sensor.isVideoOnly) {
			// Point cloud defaults
			pc_desc.id = sensor.name;
			pc_desc.default_request.id = sensor.name;
			pc_desc.default_request.pc_type = PointCloudStreamRequest::XYZRGB;
			pc_desc.default_request.bitrate = PointCloudStreamRequest::LOW;
			pc_desc.default_request.quality = PointCloudStreamRequest::HIGH;
			pc_desc.default_request.max_depth = 5.5;

			// Combined defaults
			combined_desc.id = sensor.name;
			combined_desc.default_request.id = sensor.name;
			combined_desc.default_request.pc_type = VideoPointCloudCombinedRequest::XYZRGB;
			combined_desc.default_request.bitrate = VideoPointCloudCombinedRequest::LOW;
			combined_desc.default_request.quality = VideoPointCloudCombinedRequest::HIGH;
			combined_desc.default_request.max_depth = 5.5;
			}

				// ZED camera?
			if (sensor.isItZed) {
			// Video
			video_desc.default_request.width  = 1920;   // (2208x1242)@15, (1920x1080)@30, (1280x720)@60, (640x480)@100
			video_desc.default_request.height = 1080;
			video_desc.stereo_settings.push_back(VideoStreamDescription::MONO);
			video_desc.stereo_settings.push_back(VideoStreamDescription::STEREO_SBS);

			// Point cloud
			pc_desc.default_request.width  = 1920;
			pc_desc.default_request.height = 1080;
			pc_desc.default_request.framerate = 30;
			pc_desc.reference_frame = PointCloudStreamDescription::FRAME_ZED;

			// Combined
			combined_desc.reference_frame = VideoPointCloudCombinedDescription::FRAME_ZED;
			combined_desc.default_request.width  = 1920;
			combined_desc.default_request.height = 1080;
			combined_desc.default_request.framerate = 30;

				// ZED_MINI default stereo choice
				if (sensor.name == "ZED_MINI_FRONT") {
					video_desc.default_request.stereo_setting    = VideoStreamRequest::STEREO_SBS;
					combined_desc.default_request.stereo_setting = VideoPointCloudCombinedRequest::STEREO_SBS;
				} else {
					video_desc.default_request.stereo_setting    = VideoStreamRequest::MONO;
					combined_desc.default_request.stereo_setting = VideoPointCloudCombinedRequest::MONO;
				}
			}
			// RealSense camera?
			else if (sensor.isItRS) {
			// Video
				video_desc.default_request.width  = 1920;
				video_desc.default_request.height = 1080;
				video_desc.default_request.framerate = 30;
				video_desc.stereo_settings.push_back(VideoStreamDescription::MONO);
				video_desc.stereo_settings.push_back(VideoStreamDescription::STEREO_SBS);
				pc_desc.default_request.width  = 1280;
				pc_desc.default_request.height = 720;
				pc_desc.default_request.framerate = 30;  // up to 90, using 30 as default
				pc_desc.reference_frame = PointCloudStreamDescription::FRAME_REALSENSE;

				// Combined
				combined_desc.reference_frame = VideoPointCloudCombinedDescription::FRAME_REALSENSE;
				combined_desc.default_request.width  = 1280;
				combined_desc.default_request.height = 720;
				combined_desc.default_request.framerate = 30;
			
			}

			// Fill response
			res->available_streams.video_streams.push_back(video_desc);
			if (!sensor.isVideoOnly) {
				res->available_streams.point_cloud_streams.push_back(pc_desc);
				res->available_streams.video_and_point_cloud_combined_streams.push_back(combined_desc);
			}
		}

		res->available_streams.info = "Successfully retrieved and sent available stream information!";
	}

	void StartVideoStream(const std::shared_ptr<vicarios_interfaces::srv::VideoStreamEnable::Request> req,
		std::shared_ptr<vicarios_interfaces::srv::VideoStreamEnable::Response> res)
	{
		RCLCPP_INFO(this->get_logger(), "Incoming request for video stream:");

		// Build incoming settings from request + client IP
		Settings incoming_settings(client_ip);
		incoming_settings.SetFromVideoStreamRequest(req->video_stream_req, true);

		if (incoming_settings.id == "ZED_MINI_FRONT") {
			// stereo by default
			incoming_settings.SetStereoSettings(
			vicarios_interfaces::msg::VideoStreamRequest::STEREO_SBS);
		}

		// If we have previous PC params for this sensor, overwrite those bits
		for (const auto & prev : PrevParamVector) {
			if (incoming_settings.id == prev.id) {
			RCLCPP_INFO(this->get_logger(), "\tUsing previous PC parameters for id '%s'", prev.id.c_str());
			incoming_settings.SetPointCloudSettings(prev.pc_type, prev.depthRange, true);
			break;
			}
		}

		if (!VicariosServer) {
			RCLCPP_ERROR(this->get_logger(), "\tVicariosServer is not valid! Failure.");
			// Populate an error response and return
			res->response.id = incoming_settings.id;
			res->response.port = "-1";
			res->response.info = "VicariosServer is not valid";
			res->response.stream_type = vicarios_interfaces::msg::StreamResponse::VIDEO;
			return;
		}

		std::string status;
		const bool ok = VicariosServer->StartStream(incoming_settings, VicariosSensors::StreamType::VIDEO);
		status = ok
			? "Required video stream has been initialized and started by server."
			: "Could not start required stream.";

		// Fill response
		res->response.id = incoming_settings.id;
		res->response.port = std::to_string(incoming_settings.videoPort);
		res->response.info = status;
		res->response.stream_type = vicarios_interfaces::msg::StreamResponse::VIDEO;
	}

	void StartPointCloudStream(const std::shared_ptr<vicarios_interfaces::srv::PointCloudStreamEnable::Request> req,
									std::shared_ptr<vicarios_interfaces::srv::PointCloudStreamEnable::Response> res)
	{
		auto logger = rclcpp::get_logger("vicarios_streaming_server");

		RCLCPP_INFO(logger, "Incoming request for PCL stream:");

		// Build incoming settings from request + client IP
		Settings incoming_settings(client_ip);
		// Make sure SetFromPCStreamRequest has an exact ROS 2 signature:
		//   void SetFromPCStreamRequest(const vicarios_interfaces::msg::PointCloudStreamRequest&, bool)
		incoming_settings.SetFromPCStreamRequest(req->pc_stream_req, /*verbose=*/true);

		if (incoming_settings.id == "ZED_MINI_FRONT") {
			// Use ROS 2 enum value
			incoming_settings.SetStereoSettings(
			vicarios_interfaces::msg::VideoStreamRequest::STEREO_SBS);
		}

		// If we have previous stereo/image params for this sensor, apply them
		for (const auto & prev : PrevParamVector) {
			if (incoming_settings.id == prev.id) {
			incoming_settings.view = prev.view;
			incoming_settings.imageType = prev.imageType;
			break;
			}
		}

		if (!VicariosServer) {
			RCLCPP_ERROR(logger, "VicariosServer is not valid! Failure.");
			res->response.id = incoming_settings.id;
			res->response.port = "-1";
			res->response.info = "VicariosServer is not valid";
			res->response.stream_type = vicarios_interfaces::msg::StreamResponse::POINTCLOUD;
			return;
		}

		const bool ok =
			VicariosServer->StartStream(incoming_settings, VicariosSensors::StreamType::POINTCLOUD);

		// Fill response
		res->response.id = incoming_settings.id;
		res->response.port = std::to_string(incoming_settings.pclPort);
		res->response.info = ok
			? "Required point cloud stream has been initialized and started by server."
			: "Could not start required stream.";
		res->response.stream_type = vicarios_interfaces::msg::StreamResponse::POINTCLOUD;
	}

	void StartCombinedStream(const std::shared_ptr<vicarios_interfaces::srv::VideoPointCloudStreamEnable::Request> req,
								 std::shared_ptr<vicarios_interfaces::srv::VideoPointCloudStreamEnable::Response> res)
	{
		auto logger = rclcpp::get_logger("vicarios_streaming_server");
		RCLCPP_INFO(logger, "Incoming request for combined video and pcl stream:");

		// Build settings from request + client IP
		Settings paramObj(client_ip);
		// Make sure this overload is the ROS 2 one (const ref to msg type)
		paramObj.SetFromCombinedStreamRequest(req->video_pc_combined_stream_req, /*verbose=*/true);

		// Map IOs (serial/video/pcl/audio) from your sensor table
		bool found = false;
		for (std::size_t i = 0; i < sensor_data_vector.size(); ++i) {   // <- fixed: < size()
			if (paramObj.id == sensor_data_vector[i].name) {
			paramObj.SetIOs(sensor_data_vector[i]);
			found = true;
			break;
			}
		}
		if (!found) {
			RCLCPP_WARN(logger, "No matching sensor entry for id '%s' to set IOs.", paramObj.id.c_str());
		}

		if (!VicariosServer) {
			RCLCPP_ERROR(logger, "VicariosServer is not valid! Failure.");
			res->response.id = paramObj.id;
			res->response.port_video = "-1";
			res->response.port_point_cloud = "-1";
			res->response.info = "VicariosServer is not valid";
			res->response.stream_type =
			vicarios_interfaces::msg::StreamResponse::VIDEO_AND_POINTCLOUD;
			return;
		}

		const bool ok =
			VicariosServer->StartStream(paramObj, VicariosSensors::StreamType::COMBINED);

		// Fill response
		res->response.id = paramObj.id;
		res->response.port_video = std::to_string(paramObj.videoPort);
		res->response.port_point_cloud = std::to_string(paramObj.pclPort);
		res->response.info = ok
			? "Required combined stream has been initialized and started by server."
			: "Could not start required stream.";
		res->response.stream_type =	vicarios_interfaces::msg::StreamResponse::VIDEO_AND_POINTCLOUD;
	}




    rclcpp::TimerBase::SharedPtr timer_;
    size_t count_;
	std::string client_ip;
	std::vector<Settings> PrevParamVector;              // whatever type holds .id, .pc_type, .depthRange
	std::vector<SensorInfo> sensor_data_vector;

	VicariosStreamingServer* VicariosServer =  VicariosStreamingServer::GetInstance("192.168.88.76");
	rclcpp::Service<vicarios_interfaces::srv::AvailableServerStreams>::SharedPtr srv_available_;
	rclcpp::Service<vicarios_interfaces::srv::VideoStreamEnable>::SharedPtr srv_video_;
	rclcpp::Service<vicarios_interfaces::srv::PointCloudStreamEnable>::SharedPtr srv_pcl_;
	rclcpp::Service<vicarios_interfaces::srv::VideoPointCloudStreamEnable>::SharedPtr srv_combined_;
	rclcpp::Service<vicarios_interfaces::srv::StreamStop>::SharedPtr srv_stop_;
	//rclcpp::Subscription<vicarios_interfaces::msg::PointCloudFilter>::SharedPtr sub_filter_;

};




void RosLoop(int argc, char * argv[])
{
	rclcpp::init(argc, argv);

    auto node = std::make_shared<StreamingNode>();
    
	rclcpp::spin(node);
    rclcpp::shutdown();


}

int main(int argc, char * argv[])
{
	cout<<endl << endl <<"VICARIOS STREAMING SERVER STARTUP"<<endl<<endl;


	// launch nodes, services, and ros loop
	// will keep main from returning, as it wraps a ros::spin() call
	RosLoop(argc, argv);
   
	return 0;
}